#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include "defs.h"
#include "helpers.h"

int main() {
    // seed random number generator
    srand(time(NULL));

    // initialize house and populate rooms
    struct House house;
    house_init(&house);
    house_populate_rooms(&house);

    // initialize ghost
    ghost_init(&house.ghost, &house);

    // ------ loop to get hunter names and IDs until "done" ------
    printf("Ghost Hunt Simulator\n");
    printf("====================\n\n");
    
    char name[MAX_HUNTER_NAME];
    
    while (1) {
        printf("Enter hunter name (or 'done' to start): ");
        if (fgets(name, MAX_HUNTER_NAME, stdin) == NULL) {
            break;
        }
        
        // remove newline if present
        size_t len = strlen(name);
        if (len > 0 && name[len - 1] == '\n') {
            name[len - 1] = '\0';
        }
        
        // check if user typed "done"
        if (strcmp(name, "done") == 0) {
            break;
        }
        
        // check for empty name
        if (strlen(name) == 0) {
            printf("Name cannot be empty. Try again.\n");
            continue;
        }

	// ask for hunter ID
	int id;
	while (1) {
	  char buf[32];
	  printf("Enter an integer ID for this hunter: ");
	  if (fgets(buf, sizeof(buf), stdin) == NULL) {
	    printf("Error reading ID, try again.\n");
	    continue;
	  }
	  if (sscanf(buf, "%d", &id) == 1) {
	    break;
	  }
	  printf("Invalid ID, eanter an integer.\n");
	}
	
        
        // create and initialize hunter
        struct Hunter hunter;
        hunter_init(&hunter, name, id, house.starting_room, &house.case_file);
        
        // add hunter to the house
        hunters_array_append(&house, &hunter);
        
        printf("Hunter %d (%s) added to the investigation.\n\n", id, name);
        id++;
    }
    
    // check if we have any hunters
    if (house.hunter_count == 0) {
        printf("\nNo hunters entered. Exiting simulation.\n");
        house_cleanup(&house);
        return 0;
    }

    // ------ end of loops to get hunter names/IDs ------
    
    printf("\nStarting simulation with %d hunter(s)...\n\n", house.hunter_count);
    
    // create ghost thread
    pthread_t ghost_tid;
    if (pthread_create(&ghost_tid, NULL, ghost_thread, &house.ghost) != 0) {
        fprintf(stderr, "Error creating ghost thread\n");
        house_cleanup(&house);
        return 1;
    }
    
    // create hunter threads
    pthread_t* hunter_tids = malloc(house.hunter_count * sizeof(pthread_t));
    if (!hunter_tids) {
        fprintf(stderr, "Error allocating memory for hunter threads\n");
        house_cleanup(&house);
        return 1;
    }
    
    for (int i = 0; i < house.hunter_count; i++) {
        if (pthread_create(&hunter_tids[i], NULL, hunter_thread, &house.hunters[i]) != 0) {
            fprintf(stderr, "Error creating hunter thread %d\n", i);
            free(hunter_tids);
            house_cleanup(&house);
            return 1;
        }
    }
    
    // wait for all threads to complete
    pthread_join(ghost_tid, NULL);
    
    for (int i = 0; i < house.hunter_count; i++) {
        pthread_join(hunter_tids[i], NULL);
    }
    
    free(hunter_tids);
    
    // display results
    printf("\n========================================\n");
    printf("SIMULATION COMPLETTE - FINAL RESULTS\n");
    printf("========================================\n\n");
    
    // display ghost information
    printf("Ghost Type: %s\n", ghost_to_string(house.ghost.type));
    printf("Ghost Evidence Signature: ");
    
    // display which evidence types the ghost leaves
    const enum EvidenceType* all_ev = NULL;
    int ev_count = get_all_evidence_types(&all_ev);
    int printed = 0;
    for (int i = 0; i < ev_count; i++) {
        if (evidence_has((EvidenceByte)house.ghost.type, all_ev[i])) {
            if (printed > 0) printf(", ");
            printf("%s", evidence_to_string(all_ev[i]));
            printed++;
        }
    }
    printf("\n\n");
    
    // display evidence collected by hunters
    printf("Evidence Collected: ");
    if (house.case_file.collected == 0) {
        printf("None\n");
    } else {
        printed = 0;
        for (int i = 0; i < ev_count; i++) {
            if (evidence_has(house.case_file.collected, all_ev[i])) {
                if (printed > 0) printf(", ");
                printf("%s", evidence_to_string(all_ev[i]));
                printed++;
            }
        }
        printf("\n");
    }
    
    // check if collected evidence matches any ghost type
    if (evidence_is_valid_ghost(house.case_file.collected)) {
        // find which ghost type it matches
        const enum GhostType* all_ghosts = NULL;
        int ghost_count = get_all_ghost_types(&all_ghosts);
        
        for (int i = 0; i < ghost_count; i++) {
            if ((EvidenceByte)all_ghosts[i] == house.case_file.collected) {
                printf("Identified Ghost Type: %s\n", ghost_to_string(all_ghosts[i]));
                
                if (all_ghosts[i] == house.ghost.type) {
                    printf("Result: CORRECT IDENTIFICATION!\n");
                } else {
                    printf("Result: INCORRECT (actual was %s)\n", 
                           ghost_to_string(house.ghost.type));
                }
                break;
            }
        }
    } else {
        printf("Identified Ghost Type: Unknown (insufficient or invalid evidence)\n");
        printf("Result: INVESTIGATION INCOMPLETE\n");
    }
    
    printf("\n");
    
    // display hunter exit reasons
    printf("Hunter Results:\n");
    printf("---------------\n");
    for (int i = 0; i < house.hunter_count; i++) {
        struct Hunter* h = &house.hunters[i];
        printf("  %s (ID: %d): Exited due to %s (Fear: %d, Boredom: %d)\n",
               h->name,
               h->id,
               exit_reason_to_string(h->exit_reason),
               h->fear,
               h->boredom);
    }
    
    printf("\n========================================\n");
    
    // cleanup all resources
    house_cleanup(&house);
    
    return 0;
}
