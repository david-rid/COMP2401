// house.c
// this file manages the global House

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "defs.h"

// ------ HUNTERS DYNAMIC ARRAY HELPERS ------

// initialize the hunters array fields to a safe empty state.
void hunters_array_init(struct House* house) {
    if (!house) { printf("ERROR: house is NULL"); return; }

    house->hunters = NULL; // no memory allocated yet
    house->hunter_count = 0; // no active hunters
    house->hunter_capacity = 0; // capacity matches allocation (0)
}

// append a new Hunter to the dynamic array resizing if needed
void hunters_array_append(struct House* house, const struct Hunter* src) {
    if (!house || !src) { printf("ERROR: house or src is NULL"); return; }

    // if we have no space left grow the array
    if (house->hunter_count >= house->hunter_capacity) {

        // strategy:
        //- if capacity is 0, start with 4
        //- otherwise double it
        int new_capacity = (house->hunter_capacity == 0) ? 4 : house->hunter_capacity * 2;

        // realloc hunter
        struct Hunter* new_block =
            realloc(house->hunters, new_capacity * sizeof(struct Hunter));

        // allocation failed keep existing array unchanged
        // we simply give up on appending this hunter.
        if (!new_block) { printf("ERROR: reallocation of hunter failed"); return; }

        // update pointer + capacity after successful realloc
        house->hunters = new_block;
        house->hunter_capacity = new_capacity;
    }

    // copy the Hunter struct into the next free slot
    // this is a shallow copy
    house->hunters[house->hunter_count] = *src; // struct copy
    house->hunter_count++;
}

// free all hunters and their internal resources
void hunters_array_cleanup(struct House* house) {
    if (!house) { printf("ERROR: house is NULL"); return; }

    // first, let each Hunter clean up its own internal data
    for (int i = 0; i < house->hunter_count; i++) {
        hunter_cleanup(&house->hunters[i]);
    }

    // then free the dynamic array itself
    free(house->hunters);
    house->hunters = NULL;
    house->hunter_count = 0;
    house->hunter_capacity = 0;
}

// ------ HOUSE LIFECYCLE FUNCTIONS ------

// initialize a House to a clean consistent starting state.
void house_init(struct House* house) {
    if (!house) { printf("ERROR: house is NULL"); return; }

    // zero out the entire structz so all fields start as 0/NULL
    memset(house, 0, sizeof(*house));

    // explicitly set some key fields
    house->room_count = 0;
    house->starting_room = NULL;

    // prepare the resizable hunters array
    hunters_array_init(house);

    // prepare the shared CaseFile (evidence bitmask + mutex)
    casefile_init(&house->case_file);
    // NOTE: ghost_init() should be called from main() AFTER rooms are populated
}

// clean up all dynamic / OS-level resources owned by the House
void house_cleanup(struct House* house) {
    if (!house) { printf("ERROR: house is NULL"); return; }

    // clean up hunters + their stacks
    hunters_array_cleanup(house);

    // clean up ghost
    ghost_cleanup(&house->ghost);

    // destroy room semaphores
    for (int i = 0; i < house->room_count; i++) {
        sem_destroy(&house->rooms[i].mutex);
    }

    // destroy casefile semaphore
    sem_destroy(&house->case_file.mutex);
}
