// ghost.c
// handles the ghost's initialization, behaviour loop, and movement
// between rooms, including safe locking patterns for multi-threading

#include <stdlib.h>
#include <stdio.h>
#include "defs.h"
#include "helpers.h"

// ------ INTERNAL LOCK HELPERS ------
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

// ------ RANDOM GHOST EVIDENCE PICKER ------
// The ghost type (enum GhostType) is encoded as a bitmask of the
// evidence types it can produce. This helper chooses ONE of those
// evidence types at random when the ghost "haunts" a room

// choose one of the ghost's three evidence types at random
static enum EvidenceType pick_ghost_evidence(enum GhostType ghost_type) {
    const enum EvidenceType* all = NULL;
    int count = get_all_evidence_types(&all);

    // temporary array to store the subset of evidence types that this ghost can actually produce
    enum EvidenceType options[7];
    int opt_count = 0;

    // treat the ghost type as a bitmask of allowed evidence types
    EvidenceByte mask = (EvidenceByte)ghost_type;

    // for each known evidence type, check if that bit is set in mask
    for (int i = 0; i < count; i++) {
        if (mask & (EvidenceByte)all[i]) {
            options[opt_count++] = all[i];
        }
    }

    // safety fallback: if this ghost type somehow maps to no evidence, j ust return a default so we dont crash.
    if (opt_count <= 0) {
        return EV_EMF; // fallback
    }

    // pick one of the valid evidence options uniformly at random
    int index = rand_int_threadsafe(0, opt_count);
    return options[index];
}

// ------ GHOST LIFECYCLE ------

// initialize the ghost: choose its type and a random starting room
void ghost_init(struct Ghost* ghost, struct House* house) {
    if (!ghost || !house) { printf("ERROR: ghost or house is NULL"); return; }

    // basic identity
    ghost->id = DEFAULT_GHOST_ID;

    // randomly choose ghost type from the global list
    const enum GhostType* types = NULL;
    int type_count = get_all_ghost_types(&types);
    if (type_count > 0 && types) {
        int index = rand_int_threadsafe(0, type_count);
        ghost->type = types[index];
    } else {
        // fallback ghost type if something goes wrong.
        ghost->type = GH_SPIRIT;
    }

    // initial boredom: 0, and the ghost is active & hasn't exited
    ghost->boredom = 0;
    ghost->has_exited = false;
    ghost->running = true;

    // random starting room inside the house
    if (house->room_count > 0) {
        int index = rand_int_threadsafe(0, house->room_count);
        struct Room* start = &house->rooms[index];

        ghost->current_room = start;

        // attach ghost to that room under the rooms mutex
        sem_wait(&start->mutex);
        start->ghost = ghost;
        sem_post(&start->mutex);

        // log initial state for debugging
        log_ghost_init(ghost->id, start->name, ghost->type);
    } else {
        // if there are no rooms the ghost cant really exist anywhere
        ghost->current_room = NULL;
    }
}

// REMOVE?
// Currently, ghost_cleanup doesn't have anything to free, but keeping
// the function here makes it easy to evolve later (e.g., if Ghost
// ever owns dynamic memory or semaphores).
void ghost_cleanup(struct Ghost* ghost) {
    (void)ghost; // suppress unused parameter warning
}

// ------ GHOST BEHAVIOUR LOOP ------
// ghost_take_turn = one iteration of the ghost's "AI"
// this function is repeatedly called by ghost_thread until the ghost becomes too bored and exits or the simulation ends

// one loop iteration of the ghost behaviour
void ghost_take_turn(struct Ghost* ghost) {
    if (!ghost || !ghost->running || ghost->has_exited) { return; }

    struct Room* room = ghost->current_room;
    if (!room) {
        // if current_room is NULL there is nowhere to act
        ghost->running = false;
        return;
    }

    // ---- R-13: Stats / hunter presence check ----
    bool hunters_present = false;

    // lock the room to safely read/update shared fields
    sem_wait(&room->mutex);
    hunters_present = (room->hunter_count > 0);

    if (hunters_present) {
        // if any hunters are in the room, ghost is "entertained" and boredom is reset to 0.
        ghost->boredom = 0;
    } else {
        // if alone boredom increases by 1
        ghost->boredom++;
    }
    sem_post(&room->mutex);

    // ---- R-14: Exit if too bored ----
    if (ghost->boredom > ENTITY_BOREDOM_MAX) {
        // remove the ghost from the room under the lock.
        sem_wait(&room->mutex);
        room->ghost = NULL;
        sem_post(&room->mutex);

        ghost->has_exited = true;
        ghost->running = false;

        // report that the ghost has left due to boredom
        log_ghost_exit(ghost->id, ghost->boredom, room->name);
        ghost->current_room = NULL;
        return;
    }

    // ---- R-15: Random action: idle / haunt / move ----
    int action = rand_int_threadsafe(0, 3); // 0 = idle, 1 =haunt, 2=move

    if (action == 0) {
        // 0: idle do nothing but log it
        log_ghost_idle(ghost->id, ghost->boredom, room->name);
        return;
    }

    if (action == 1) {
        // 1: Haunt:drop evidence that matches this ghosts type
        enum EvidenceType ev = pick_ghost_evidence(ghost->type);

        // safely modify the rooms evidence bitmask
        sem_wait(&room->mutex);
        room_add_evidence(room, ev);
        sem_post(&room->mutex);

        log_ghost_evidence(ghost->id, ghost->boredom, room->name, ev);
        return;
    }

    // 2: move: but only if there are NO hunters in the room
    // (R-15.3 in the spec: ghost won't move when hunters are present.)
    if (hunters_present) {
        log_ghost_idle(ghost->id, ghost->boredom, room->name);
        return;
    }

    // if this room has no connections, we cant move anywhere
    if (room->connection_count <= 0) {
        log_ghost_idle(ghost->id, ghost->boredom, room->name);
        return;
    }

    // choose a random neighboring room to move into
    int index = rand_int_threadsafe(0, room->connection_count);
    struct Room* dest = room->connections[index];

    // double-check that the destination is valid and not the same room
    if (!dest || dest == room) {
        log_ghost_idle(ghost->id, ghost->boredom, room->name);
        return;
    }

    // move between rooms with two-room locking to avoid deadlocks
    // with other entities moving at the same time
    lock_two_rooms(room, dest);

    // remove ghost from current room, add to destination
    room->ghost = NULL;
    dest->ghost = ghost;
    ghost->current_room = dest;

    unlock_two_rooms(room, dest);

    log_ghost_move(ghost->id, ghost->boredom, room->name, dest->name);
}

// this is the pthread entry point for the ghost thread
// it repeatedly calls ghost_take_turn until the ghost stops running
void* ghost_thread(void* arg) {
    struct Ghost* ghost = (struct Ghost*)arg;

    while (ghost && ghost->running) {
        ghost_take_turn(ghost);
    }

    return NULL;
}
