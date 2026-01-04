// hunter.c
// This file controls hunter lifecycle and behaviour
// Hunters move around rooms, gather evidence, get scared/bored,
// and eventually either leave or solve the case.

#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "defs.h"
#include "helpers.h"

// ------ INTERNAL HELPERS ------

// Lock two room mutexes in a deterministic pointer order to avoid deadlock
// These helpers lock TWO rooms in a deterministic pointer order

// lock two rooms in deterministic order
static void lock_two_rooms(struct Room* a, struct Room* b) {
    // special case: same room pointer, only need to lock once
    if (a == b) {
        sem_wait(&a->mutex);
        return;
    }

    // decide which pointer comes first in memory.
    struct Room* first = (a < b) ? a : b;
    struct Room* second = (a < b) ? b : a;

    // lock in that order to prevent deadlocks
    sem_wait(&first->mutex);
    sem_wait(&second->mutex);
}

// unlock two roomss
static void unlock_two_rooms(struct Room* a, struct Room* b) {
    if (a == b) {
        sem_post(&a->mutex);
        return;
    }

    // order of unlock doesnt matter for avoiding deadlocks
    sem_post(&a->mutex);
    sem_post(&b->mutex);
}

// pick a new random device, preferably different from the current one.
// each hunter has a "device" that can detect one evidence type
// at the van, they can swap devices this chooses a random one
// and tries (when possible) not to pick the same device they already have
static enum EvidenceType pick_random_device(enum EvidenceType current) {
    const enum EvidenceType* devices = NULL;
    int count = get_all_evidence_types(&devices);

    // if something goes wrong and we dont get a valid list just keep the current device
    if (count <= 0 || !devices) { return current; }

    // pick a random index
    int index = rand_int_threadsafe(0, count);
    enum EvidenceType chosen = devices[index];

    // if there's more than one device type and we picked the same one
    // try the "next" one instead
    if (count > 1 && chosen == current) {
        index = (index + 1) % count;
        chosen = devices[index];
    }

    return chosen;
}

// ------ PUBLIC HUNTER API ------

// initialize a Hunters fields and place them in the starting room
void hunter_init(struct Hunter* hunter,
                 const char* name,
                 int id,
                 struct Room* start_room,
                 struct CaseFile* case_file) {

    if (!hunter || !start_room || !case_file) { return; }

    // set all fields to 0/NULL first
    memset(hunter, 0, sizeof(*hunter));

    // set name (bounded copy)
    if (name) {
        strncpy(hunter->name, name, MAX_HUNTER_NAME - 1);
        hunter->name[MAX_HUNTER_NAME - 1] = '\0';
    }

    hunter->id = id;
    hunter->current_room = start_room;
    hunter->case_file = case_file;

    // initialize breadcrumb stack used when returning to van
    roomstack_init(&hunter->path);

    // initial psychological state
    hunter->fear = 0;
    hunter->boredom = 0;
    hunter->returning_to_van = false;
    hunter->has_exited = false;

    // default exit reason, overwritten if they leave due to fear/boredom
    hunter->exit_reason = LR_EVIDENCE;
    hunter->running = true;

    // start with a random detection device
    hunter->device = pick_random_device(EV_EMF);

    // FIXED: R-16.4 - During initialization, hunter points to exit room
    // but may not be added to occupancy if room is full
    // This allows more hunters than MAX_ROOM_OCCUPANCY to start in the van
    sem_wait(&start_room->mutex);
    if (start_room->hunter_count < MAX_ROOM_OCCUPANCY) {
        room_add_hunter(start_room, hunter);
    }
    // Hunter still points to start_room even if not added to occupancy
    sem_post(&start_room->mutex);

    // log that the hunter has entered the house
    log_hunter_init(hunter->id, start_room->name, hunter->name, hunter->device);
}

// clean up hunter-specific resources
void hunter_cleanup(struct Hunter* hunter) {
    if (!hunter) { return; }
    // free any nodes in the breadcrumb RoomStack
    roomstack_clear(&hunter->path);
    hunter->current_room = NULL;
}

// one full iteration of the hunter's behaviour loop
// this function is repeatedly called by hunter_thread until the
// hunter leaves the game (due to fear, boredom, or solved case)
void hunter_take_turn(struct Hunter* hunter) {
    if (!hunter || !hunter->running || hunter->has_exited) { return; }

    struct Room* room = hunter->current_room;

    // if the hunter somehow has no room stop the loop
    if (!room) {
        hunter->running = false;
        return;
    }

    // ---- R-17: Update stats based on ghost presence ----
    bool ghost_present = false;

    // lock room to read ghost pointer and update boredom/fear
    sem_wait(&room->mutex);
    ghost_present = (room->ghost != NULL);

    if (ghost_present) {
        // if ghost is here, hunter is not bored but gets more afraid
        hunter->boredom = 0;
        hunter->fear++;
    } else {
        // if no ghost, boredom increases
        hunter->boredom++;
    }
    sem_post(&room->mutex);

    // ---- R-18: Van / exit room check ----
    if (room->is_exit) {

        // at the van, we are not in "return to van" mode anymore
        // and breadcrumbs are no longer needed.
        roomstack_clear(&hunter->path);
        hunter->returning_to_van = false;

        bool solved = false;

        // check if the case has been solved by any hunter
        sem_wait(&hunter->case_file->mutex);
        solved = hunter->case_file->solved;
        sem_post(&hunter->case_file->mutex);

        if (solved) {
            // case is solved: hunter leaves the house here
            sem_wait(&room->mutex);
            room_remove_hunter(room, hunter);
            sem_post(&room->mutex);

            hunter->has_exited = true;
            hunter->running = false;
            hunter->exit_reason = LR_EVIDENCE;

            log_exit(hunter->id,
                     hunter->boredom,
                     hunter->fear,
                     room->name,
                     hunter->device,
                     hunter->exit_reason);

            hunter->current_room = NULL;
            return;
        } else {
            // case not solved, so swap device at van for a new one
            enum EvidenceType new_device = pick_random_device(hunter->device);
            if (new_device != hunter->device) {
                log_swap(hunter->id,
                         hunter->boredom,
                         hunter->fear,
                         hunter->device,
                         new_device);
                hunter->device = new_device;
            }
            // if device happens to be the same, nothing changes
        }
    }

    // ---- R-19: Boredom / fear exit conditions ----
    if (hunter->fear > HUNTER_FEAR_MAX || hunter->boredom > ENTITY_BOREDOM_MAX) {
        // determine whether they leave due to fear or boredom
        enum LogReason reason =
            (hunter->fear > HUNTER_FEAR_MAX) ? LR_AFRAID : LR_BORED;

        // remove from current room
        sem_wait(&room->mutex);
        room_remove_hunter(room, hunter);
        sem_post(&room->mutex);

        hunter->has_exited = true;
        hunter->running = false;
        hunter->exit_reason = reason;

        log_exit(hunter->id,
                 hunter->boredom,
                 hunter->fear,
                 room->name,
                 hunter->device,
                 reason);

        hunter->current_room = NULL;
        return;
    }

    // ---- R-20: Attempt to gather evidence ----
    bool found_evidence = false;

    // check if the room contains evidence that matches the hunters device
    sem_wait(&room->mutex);
    if (evidence_has(room->evidence, hunter->device)) {
        // remove that evidence from the room and mark as found
        evidence_clear(&room->evidence, hunter->device);
        found_evidence = true;
    }
    sem_post(&room->mutex);

    if (found_evidence) {
        // add this evidence to the shared case file
        casefile_add_evidence(hunter->case_file, hunter->device);

        // log that this hunter found evidence
        log_evidence(hunter->id,
                     hunter->boredom,
                     hunter->fear,
                     room->name,
                     hunter->device);

        // if we are not already returning to the van and not already at van
        // we flip into "return to van" mode
        if (!room->is_exit && !hunter->returning_to_van) {
            hunter->returning_to_van = true;
            log_return_to_van(hunter->id,
                              hunter->boredom,
                              hunter->fear,
                              room->name,
                              hunter->device,
                              true); // heading home
        }
    } else {
        // small random chance to return to van even WITHOUT finding evidence
        if (!room->is_exit && !hunter->returning_to_van) {
            int roll = rand_int_threadsafe(0, 10); // 10% chance when == 0
            if (roll == 0) {
                hunter->returning_to_van = true;
                log_return_to_van(hunter->id,
                                  hunter->boredom,
                                  hunter->fear,
                                  room->name,
                                  hunter->device,
                                  true); // heading home
            }
        }
    }

    // ---- R-21: Movement via breadcrumb stack / exploration ----
    struct Room* dest = NULL;

    // if we are in "returning to van" mode and not already at the van
    // follow breadcrumbs back using the RoomStack.
    if (hunter->returning_to_van && !room->is_exit) {
        struct Room* next_back = roomstack_pop(&hunter->path);
        if (next_back) {
            dest = next_back;
        } else {
            // if there's no breadcrumb path, fall back to exploration mode
            hunter->returning_to_van = false;
        }
    }

    // if we still don't have a destination (either exploring OR returning without breadcrumbs) pick a random connected room
    if (!dest) {
        if (room->connection_count <= 0) {
            // no neighbors to move to; stay put
            return;
        }
        int index = rand_int_threadsafe(0, room->connection_count);
        dest = room->connections[index];
    }

    // double-check dest is valid and not the same room
    if (!dest || dest == room) {
        return;
    }

    // move with two-room locking and capacity check
    lock_two_rooms(room, dest);

    // if destination room is full of hunters, we can't move there
    if (dest->hunter_count >= MAX_ROOM_OCCUPANCY) {
        // movement fails; we must undo any breadcrumb pop we did
        unlock_two_rooms(room, dest);

        if (hunter->returning_to_van) {
            // if we popped 'dest' previously as a breadcrumb, put it back
            // so our path is still valid
            roomstack_push(&hunter->path, dest);
        }
        return;
    }

    // perform move: remove from current room, add to destination
    room_remove_hunter(room, hunter);
    room_add_hunter(dest, hunter);

    struct Room* from_room = room;
    hunter->current_room = dest;

    // if we are exploring (not returning to van) and the new room is not
    // the exit, push the previous room onto the breadcrumb stack
    if (!hunter->returning_to_van && !dest->is_exit) {
        roomstack_push(&hunter->path, from_room);
    }

    // if we have just arrived at the van while returning, log completion
    // and clear the breadcrumb trail
    if (hunter->returning_to_van && dest->is_exit) {
        log_return_to_van(hunter->id,
                          hunter->boredom,
                          hunter->fear,
                          dest->name,
                          hunter->device,
                          false); // completed return
        hunter->returning_to_van = false;
        roomstack_clear(&hunter->path);
    }

    // release both room locks
    unlock_two_rooms(room, dest);

    // log the movement from from_room to dest
    log_move(hunter->id,
             hunter->boredom,
             hunter->fear,
             from_room->name,
             dest->name,
             hunter->device);
}

// pthread entry point for a hunter thread
// just a loop calling hunter_take_turn until the hunter stops running
void* hunter_thread(void* arg) {
    struct Hunter* hunter = (struct Hunter*)arg;

    while (hunter && hunter->running) {
        hunter_take_turn(hunter);
        // no explicit sleep needed; logging already includes a nanosleep
    }

    return NULL;
}