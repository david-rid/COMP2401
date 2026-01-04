// room.c
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "defs.h"

// ---------- ROOM STACK ----------
// this is a classic stack (LIFO) implemented with a linked list of RoomNode

void roomstack_init(struct RoomStack* stack) {
    if (!stack) { printf("ERROR: stack is NULL"); return; }
    // an empty stack has no top node.
    stack->top = NULL;
}

// push new room to stack
void roomstack_push(struct RoomStack* stack, struct Room* room) {
    if (!stack || !room) { printf("ERROR: stack or room is NULL"); return; }

    // allocate a new node for the stack
    struct RoomNode* node = malloc(sizeof(struct RoomNode));

    // out of memory so safest thing is to do nothing we just fail to push this room
    if (!node) { printf("ERROR: our of memory."); return; }

    // new node points to the room and sits on top of the old top
    node->room = room;
    node->next = stack->top;

    // top of the stack now becomes this new node
    stack->top = node;
}

// pop from roomstack
struct Room* roomstack_pop(struct RoomStack* stack) {
    if (!stack || !stack->top) { printf("ERROR: empty stack or invalid pointer."); return NULL; }

    // grab the top node.
    struct RoomNode* node = stack->top;
    struct Room* room = node->room;

    // move the top pointer to the next node
    stack->top = node->next;

    // free the popped node
    free(node);

    // return the room it stored
    return room;
}

// clear roomstack
void roomstack_clear(struct RoomStack* stack) {
    if (!stack) { return; }

    // pop-and-free until the stack is empty
    while (stack->top) {
        struct RoomNode* node = stack->top;
        stack->top = node->next;
        free(node);
    }
}

// ---------- ROOM CORE ----------
// functions that manage the actual Room data structure itself

void room_init(struct Room* room, const char* name, bool is_exit) {
    if (!room) { printf("ERROR: room is NULL."); return; }

    // clear all fields of the Room structure to 0/NULL
    // this ensures no garbage values for pointers or counters
    memset(room, 0, sizeof(*room));

    // copy the provided name into room->name (bounded copy)
    if (name) {
        strncpy(room->name, name, MAX_ROOM_NAME - 1);
        room->name[MAX_ROOM_NAME - 1] = '\0';
    }

    // mark whether this room is the van/exit room or not.
    room->is_exit = is_exit;

    // explicitly set starting values
    room->connection_count = 0;
    room->ghost = NULL;
    room->hunter_count = 0;
    room->evidence = 0;
    
    // initialize the room's semaphore/mutex.
    // this is used to protect shared state inside the room
    // (ghost pointer, hunters[], evidence, etc.) from race conditions
    sem_init(&room->mutex, 0, 1);
}

// helper to connect one room to another in ONE direction
static void room_connect_one_way(struct Room* from, struct Room* to) {
    if (!from || !to) { return; }

    // no more space for additional connections
    if (from->connection_count >= MAX_CONNECTIONS) { return; }

    // avoid duplicate connections
    for (int i = 0; i < from->connection_count; i++) {
        if (from->connections[i] == to) { return; } // already conected
    }

    // Append 'to" to the connections array and increment count
    from->connections[from->connection_count++] = to;
}

// Make a bidirectional / undirected connection between two rooms
// onnect a -> b AND b -> a
void room_connect(struct Room* a, struct Room* b) {
    room_connect_one_way(a, b);
    room_connect_one_way(b, a);
}

// add evidence into this room.
void room_add_evidence(struct Room* room, enum EvidenceType type) {
    if (!room) { return; }
    evidence_set(&room->evidence, type);
}

// ---------- HUNTER ROOM MEMBERSHIP ----------

// add a hunter to a room s hunter list, respecting max occupancy
void room_add_hunter(struct Room* room, struct Hunter* hunter) {
    if (!room || !hunter) { return; }

    if (room->hunter_count >= MAX_ROOM_OCCUPANCY) { return; }// Enforce the maximum occupancy rule.

    // avoid duplicates
    for (int i = 0; i < room->hunter_count; i++) {
        if (room->hunters[i] == hunter) { return; }
    }

    // put the hunter in the next free slot and increment count
    room->hunters[room->hunter_count++] = hunter;
}

// remove a hunter from a room’s hunter list, if present
void room_remove_hunter(struct Room* room, struct Hunter* hunter) {
    if (!room || !hunter) { return; }

    for (int i = 0; i < room->hunter_count; i++) {
        if (room->hunters[i] == hunter) {
            room->hunters[i] = room->hunters[room->hunter_count - 1];
            room->hunter_count--;
            break;
        }
    }
}
