#include "defs.h"

static void p_retarget(Room *r, LogEntry *old_addr, LogEntry *new_addr);

/* ---- entry comparator -------------------------------------------
   Order: room name ASC, then type ASC by #define value, then timestamp ASC
   Returns <0 if a<b, >0 if a>b, 0 if equal.
----------------------------------------------------------------------------- */
int entry_cmp(const LogEntry *a, const LogEntry *b) {

  // defensive checks
  if (a == NULL || b == NULL) { return 0; }
  if (a->room == NULL || b->room == NULL) { return 0; }
  if (a->room->name[0] == '\0' || b->room->name[0] == '\0') { return 0; }

  // return by room name
  int lexiComp = strcmp(a->room->name, b->room->name);
  if (lexiComp != 0) { return lexiComp; }

  // return by type ascending
  if (a->data.type != b->data.type) {
    if (a->data.type > b->data.type) {
      return 1;
    } else {
      return -1;
    }
  }

  // return by timestamp asc
  if (a->timestamp != b->timestamp) {
    // earlier timestamp first
    if (a->timestamp < b->timestamp) {
      return -1;
    } else {
      return 1;
    }
  }

  // all checks equa l
  return 0;
}

/* ---- rooms_find ------------------------------------------------------------
   Purpose: Find a room by name.
   Params:
    - rc (in): room collection
    - room_name (in): C-string room name
   Returns: pointer to room or NULL if not found or on error
----------------------------------------------------------------------------- */
Room* rooms_find(RoomCollection *rc, const char *room_name) {

  // bad arg s
  if (rc == NULL || room_name == NULL) { return NULL; }

  for (int i = 0; i < rc->size; i++) {
    if (strcmp(rc->rooms[i].name, room_name) == 0) {
      return &(rc->rooms[i]);
    }
  }

  // not found
  return NULL;
}

/* ---- rooms_add -------------------------------------------------------------
   Purpose: Add a room if it does not already exist.
   Params:
     - rc (in/out): room collection
     - room_name (in): C-string room name
   Returns: C_ERR_OK, C_ERR_NULL_PTR, C_ERR_DUPLICATE, C_ERR_FULL_ARRAY
----------------------------------------------------------------------------- */
int rooms_add(RoomCollection *rc, const char *room_name) {

  if (rc == NULL || room_name == NULL) { return C_ERR_NULL_PTR; }

  if (rc->size >= MAX_ARR) { return C_ERR_FULL_ARRAY; }

  // check for duplicate
  for (int i = 0; i < rc->size; i++) {
    if (strcmp(rc->rooms[i].name, room_name) == 0) {
      return C_ERR_DUPLICATE;
    }
  }

  // all checks good, can add new room
  strcpy((rc->rooms[rc->size].name), room_name);
  rc->rooms[rc->size].size = 0;

  rc->size++;
  
  return C_ERR_OK;
}

/* ---- entries_create -----------------------------------------------------------
   Purpose: Create a log entry and place it in the global entries (sorted),
            and attach a pointer to it in the owning room (append or sorted, either works)
   Params:
     - ec (in/out): entry collection (owns LogEntry storage)
     - room (in/out): room to attach entry to (must already exist)
     - type (in): TYPE_TEMP|TYPE_DB|TYPE_MOTION
     - value (in): union payload for reading
     - timestamp (in): simple int timestamp
   Returns: C_ERR_OK, C_ERR_NULL_PTR, C_ERR_FULL_ARRAY, C_ERR_INVALID
----------------------------------------------------------------------------- */
int entries_create(EntryCollection *ec, Room *room, int type, ReadingValue value, int timestamp) {

  // defensive checks
  if (ec == NULL || room == NULL) { return C_ERR_NULL_PTR; }
  if(type != TYPE_TEMP &&
     type != TYPE_DB &&
     type != TYPE_MOTION) { return C_ERR_INVALID; }
  if (ec->size >= MAX_ARR) { return C_ERR_FULL_ARRAY; }
  if (room->size >= MAX_ARR) { return C_ERR_FULL_ARRAY; }

  LogEntry tempEntry;
  tempEntry.data.type = type;
  tempEntry.data.value = value;
  tempEntry.room = room;
  tempEntry.timestamp = timestamp;

  int pos;
  for (pos = 0; pos < ec->size; pos++) {
    if (entry_cmp(&tempEntry, &(ec->entries[pos])) <= 0) {
      break;
    }
  }

  // shift entries & retarget
  for (int i = ec->size-1; i >= pos; i--) {
    
    LogEntry *source = &(ec->entries[i]);
    LogEntry *dest = &(ec->entries[i + 1]);

    *dest = *source;

    p_retarget(dest->room, source, dest);
  }

  // put new entry at correct pos
  ec->entries[pos].data.type = type;
  ec->entries[pos].data.value = value;
  ec->entries[pos].room = room;
  ec->entries[pos].timestamp = timestamp;
  ec->size++;

  LogEntry *newEntry = &(ec->entries[pos]);

  // insert pointer into rooms pointer list
  int k;
  for (k = 0; k < room->size; k++) {
    if (entry_cmp(newEntry, room->entries[k]) <= 0) {
      break;
    }
  }

  // shift room pointers to make space
  for (int j = room->size-1; j >= k; j--) {
    room->entries[j + 1] = room->entries[j];
  }

  room->entries[k] = newEntry;
  room->size++;
  
  return C_ERR_OK;
}

/* ---- entry_print -----------------------------------------------------------
   Purpose: Print one entry in a formatted row.
   Params:
     - e (in): entry to print
   Returns: C_ERR_OK, C_ERR_NULL_PTR if e is NULL, C_ERR_INVALID if room is NULL
----------------------------------------------------------------------------- */
int entry_print(const LogEntry *e) {

  // defensiv e checks
  if (e == NULL) { return C_ERR_NULL_PTR; }
  if (e->room == NULL) { return C_ERR_INVALID; }

  if (e->data.type == TYPE_TEMP) {
    printf("%-32s%-10d\t%s\t%.2f°C\n", e->room->name, e->timestamp, "TEMP", e->data.value.temperature);
  }
  else if (e->data.type == TYPE_DB) {
    printf("%-32s%-10d\t%s\t%d dB\n", e->room->name, e->timestamp, "DB", e->data.value.decibels);
  }
  else {
    printf("%-32s%-10d\t%s\t[%d,%d,%d]\n", e->room->name, e->timestamp, "MOTION",
	   e->data.value.motion[0],
	   e->data.value.motion[1],
	   e->data.value.motion[2]);
  }
  
  return C_ERR_OK;
}

/* ---- room_print ------------------------------------------------------------
   Purpose: Print a room header and all of its entries (already sorted).
   Params:
     - r (in): room to print
   Returns: C_ERR_OK, C_ERR_NULL_PTR if r is NULL
----------------------------------------------------------------------------- */
int room_print(const Room *r) {

  // defensive checks
  if (r == NULL) { return C_ERR_NULL_PTR; }

  printf("Room: %s (entries=%d)\n", r->name, r->size);
  printf("%-32s%-10s\t%s\t%s\n", "Room", "Timestamp", "Type", "Value");

  // print entries below
  for (int i = 0; i < r->size; i++) {
    entry_print(r->entries[i]);
  }
  
  return C_ERR_OK;
}

// my methods
static void p_retarget(Room *r, LogEntry *old_addr, LogEntry *new_addr) {
  for (int i = 0; i < r->size; i++) {
    if (r->entries[i] == old_addr) {
      r->entries[i] = new_addr;
      return;
    }
  }
}
