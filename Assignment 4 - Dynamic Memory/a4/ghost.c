#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "defs.h"

/* This file should contain all Ghost and GhostList specific functionality. */

int ghostCount = 0;

void ghost_create(Ghost* *ghost, const char* type) {
  if(ghost == NULL || *ghost == NULL || type == NULL) { printf("Error: ghost, *ghost, and/or type is NULL.\n"); return; }
  
  // allocate mem for ghost
  *ghost = malloc(sizeof(Ghost));
  if(!*ghost) { printf("Error: memory allocation failed.\n"); return; } // alloc didnt work
  
  // strncpy with null terimnator
  strncpy((*ghost)->type, type, MAX_STR - 1);
  (*ghost)->type[MAX_STR-1] = '\0';
  
  // assign likelihod and room set to null
  (*ghost)->likelihood = 0.0f;
  (*ghost)->room = NULL;
  
  // set ID with global var + initial id
  (*ghost)->id = GHOST_INITIAL_ID + ghostCount;
  ghostCount++; // increment because new ghost has been added
}

void ghost_print(const Ghost* ghost) {
  if(!ghost) { printf("Error: ghost is NULL.\n"); return; }
  
  printf("Ghost ID: %d, Type: %s, Likelihood: %.2f%%, Room: %s\n",
	 ghost->id, ghost->type, ghost->likelihood,
	 (ghost->room == NULL ? "no assigned room." : ghost->room->name)); // print "no assigned room." if room is NULL
}

void ghost_cleanup(Ghost* *ghost) {
  // fre mem
  free(*ghost);
  *ghost = NULL;
}

void ghostlist_init(GhostList* list) {
  // set head and tail to NULL
  list->head = NULL;
  list->tail = NULL;
}

void ghostlist_push(GhostList* list, Ghost* ghost) {
  if(list == NULL || ghost == NULL) { printf("Error: list and/or ghost is NULL.\n"); return; }
  
  // dyhnamically allocate mem for the node
  GhostNode* newNode = malloc(sizeof(GhostNode));
  if(newNode == NULL) { printf("Error: allocation failed.\n"); return; } // llooc didnt work

  // set filds
  newNode->ghost = ghost;
  newNode->next = NULL;

  // list has no entries
  if(list->head == NULL) {
    newNode->prev = NULL;
    list->head = newNode;
    list->tail = newNode; 
  }
  // list has entries
  else {
    newNode->prev = list->tail;
    list->tail->next = newNode;
    list->tail = newNode;
  }
}

void ghostlist_print(const GhostList* list) {
  if(list == NULL || list->head == NULL) { printf("Error: list is NULL or list is empty.\n"); return; }

  // cuyrrent node
  GhostNode* cur = list->head;
  
  // loop through and print
  while(cur != NULL) {
    ghost_print(cur->ghost);
    cur = cur->next;
  }
}

void ghostlist_cleanup(GhostList* list, bool free_data) {
  if(list == NULL || list->head == NULL) { printf("Error: list is NULL or list is empty.\n");  return; }

  // current node
  GhostNode* cur = list->head;

  // loop through and change
  while(cur != NULL) {
    GhostNode* next = cur->next;
    if(free_data) { ghost_cleanup(&cur->ghost); } // free ghost if free_data is true
    free(cur);
    cur = next;
  }
  list->head = NULL;
  list->tail = NULL;
}
