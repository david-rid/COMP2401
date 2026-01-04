#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "defs.h"

/* This file should contain all Room and RoomArray specific functionality. */

void room_create(Room** room, int id, const char* name) {
  if(room == NULL) { printf("Eror: room is NULL.\n"); return; }

  // allocate mem for room
  *room = malloc(sizeof(Room));
  if(!*room) { printf("Error: allocation failed.\n"); return; } // alloc didnt work

  // set fields and make sure null terminator is there
  (*room)->id = id;
  strncpy((*room)->name, name, MAX_STR - 1);
  (*room)->name[MAX_STR-1] = '\0';

  // initaliz ghost list
  ghostlist_init(&(*room)->ghosts);
}

void room_add_ghost(Room* room, Ghost* ghost, float likelihood) {
  if(room == NULL || ghost == NULL) { printf("Error: room or ghost is NULL.\n"); return; }

  // set fields
  ghost->room = room;
  ghost->likelihood = likelihood;

  // allocate mem for node
  GhostNode* newNode = malloc(sizeof(GhostNode));
  if(newNode == NULL) { printf("Error: allocation failed.\n"); return; } // alloc didnt work

  // set new node fields
  newNode->ghost = ghost;
  newNode->next = NULL;
  newNode->prev = NULL;

  // make a new node called current node (cur)
  GhostNode* cur = room->ghosts.head;

  // if the list is empty then the new node is the head and tail now
  if(cur == NULL) {
    room->ghosts.head = newNode;
    room->ghosts.tail = newNode;
    return;
  }

  // loop through and find the right location for the node
  while((cur != NULL) && cur->ghost->likelihood > likelihood) {
    cur = cur->next;
  }

  // should go at the END of the list
  if(cur == NULL) {
    newNode->prev = room->ghosts.tail;
    room->ghosts.tail->next = newNode;
    room->ghosts.tail = newNode;
  }
  // should go at the FRONT of the list
  else if(cur->prev == NULL) {
    newNode->next = cur;
    cur->prev = newNode;
    room->ghosts.head = newNode;
   
  }
  // should go somewhere in between
  else {
    newNode->next = cur;
    newNode->prev = cur->prev;
    cur->prev->next = newNode;
    cur->prev = newNode;
  }
}

void room_print(const Room* room) {
  if(room == NULL) { printf("Error: room is NULL.\n"); return; }
  printf("Room ID and name: %d, %s\n", room->id, room->name);
  printf("Ghost list of room:\n");
  ghostlist_print(&room->ghosts); 
}

void room_cleanup(Room** room) {
  if(room == NULL || *room == NULL) { printf("Error: room and/or *room is NULL.\n"); return; }

  // 0 passed as free_data so ghost structures themselves arent cleaned up
  ghostlist_cleanup(&(*room)->ghosts, 0);

  // free the room
  free(*room);
  *room = NULL;
}

void roomarray_init(RoomArray* array) {
  if(array == NULL) { printf("Error: array is NULL.\n"); return; }

  // set array counnt to 0
  array->count = 0;
  
  // set all rooms to null
  for(int i = 0; i < MAX_ROOMS; i++) {
    array->rooms[i] = NULL;
  }
}

void roomarray_add(RoomArray* array, Room* room) {
  if(array == NULL || room == NULL) { printf("Error: array or room is NULL.\n"); return; }

  // check if array is full
  if(array->count >= MAX_ROOMS) { printf("Error: array is full. Cannot add more rooms.\n"); return; }

  // store room
  array->rooms[array->count] = room;
  (array->count)++;
}

void roomarray_print(const RoomArray* array) {
  if(array == NULL) { printf("Error: array is NULL.\n"); return; }

  // print each room
  for(int i = 0; i < array->count; i++){
    room_print(array->rooms[i]);
  }
}

void roomarray_cleanup(RoomArray* array) {
  if(array == NULL) { printf("Error: array is NULL.\n"); return; }
  
  // clean up
  for (int i = 0; i < array->count; i++) {
    // if the room is not null, clean it up
    if (array->rooms[i] != NULL) { room_cleanup(&array->rooms[i]); }
  }

  // set array count back to 0
  array->count = 0;
}
