#ifndef DEFS_H
#define DEFS_H

#include <stdbool.h>
#include <semaphore.h>
#include <pthread.h>

/*
    You are free to rename all of the types and functions defined here.

    The ghost ID must remain the same for the validator to work correctly.
*/

#define MAX_ROOM_NAME 64
#define MAX_HUNTER_NAME 64
#define MAX_ROOMS 24
#define MAX_ROOM_OCCUPANCY 8
#define MAX_CONNECTIONS 8
#define ENTITY_BOREDOM_MAX 15
#define HUNTER_FEAR_MAX 15
#define DEFAULT_GHOST_ID 68057

// forward declarations
struct Room;
struct RoomNode;
struct RoomStack;
struct Hunter;
struct Ghost;
struct House;

typedef unsigned char EvidenceByte; // Just giving a helpful name to unsigned char for evidence bitmasks

enum LogReason {
    LR_EVIDENCE = 0,
    LR_BORED = 1,
    LR_AFRAID = 2
};

enum EvidenceType {
    EV_EMF          = 1 << 0,
    EV_ORBS         = 1 << 1,
    EV_RADIO        = 1 << 2,
    EV_TEMPERATURE  = 1 << 3,
    EV_FINGERPRINTS = 1 << 4,
    EV_WRITING      = 1 << 5,
    EV_INFRARED     = 1 << 6,
};

enum GhostType {
    GH_POLTERGEIST  = EV_FINGERPRINTS | EV_TEMPERATURE | EV_WRITING,
    GH_THE_MIMIC    = EV_FINGERPRINTS | EV_TEMPERATURE | EV_RADIO,
    GH_HANTU        = EV_FINGERPRINTS | EV_TEMPERATURE | EV_ORBS,
    GH_JINN         = EV_FINGERPRINTS | EV_TEMPERATURE | EV_EMF,
    GH_PHANTOM      = EV_FINGERPRINTS | EV_INFRARED    | EV_RADIO,
    GH_BANSHEE      = EV_FINGERPRINTS | EV_INFRARED    | EV_ORBS,
    GH_GORYO        = EV_FINGERPRINTS | EV_INFRARED    | EV_EMF,
    GH_BULLIES      = EV_FINGERPRINTS | EV_WRITING     | EV_RADIO,
    GH_MYLING       = EV_FINGERPRINTS | EV_WRITING     | EV_EMF,
    GH_OBAKE        = EV_FINGERPRINTS | EV_ORBS        | EV_EMF,
    GH_YUREI        = EV_TEMPERATURE  | EV_INFRARED    | EV_ORBS,
    GH_ONI          = EV_TEMPERATURE  | EV_INFRARED    | EV_EMF,
    GH_MOROI        = EV_TEMPERATURE  | EV_WRITING     | EV_RADIO,
    GH_REVENANT     = EV_TEMPERATURE  | EV_WRITING     | EV_ORBS,
    GH_SHADE        = EV_TEMPERATURE  | EV_WRITING     | EV_EMF,
    GH_ONRYO        = EV_TEMPERATURE  | EV_RADIO       | EV_ORBS,
    GH_THE_TWINS    = EV_TEMPERATURE  | EV_RADIO       | EV_EMF,
    GH_DEOGEN       = EV_INFRARED     | EV_WRITING     | EV_RADIO,
    GH_THAYE        = EV_INFRARED     | EV_WRITING     | EV_ORBS,
    GH_YOKAI        = EV_INFRARED     | EV_RADIO       | EV_ORBS,
    GH_WRAITH       = EV_INFRARED     | EV_RADIO       | EV_EMF,
    GH_RAIJU        = EV_INFRARED     | EV_ORBS        | EV_EMF,
    GH_MARE         = EV_WRITING      | EV_RADIO       | EV_ORBS,
    GH_SPIRIT       = EV_WRITING      | EV_RADIO       | EV_EMF,
};

struct CaseFile {
    EvidenceByte collected; // Union of all of the evidence bits collected between all hunters
    bool         solved;    // True when >=3 unique bits set
    sem_t        mutex;     // Used for synchronizing both fields when multithreading
};

// ------ ROOM STRUCTS IMPLEMENTATION ------

// Implement here based on the requirements, should all be allocated to the House structure
struct Room {
    char name[MAX_ROOM_NAME]; // room name
    struct Room* connections[MAX_CONNECTIONS]; // adjacent rooms
    int connection_count; // number of connections
    struct Ghost* ghost; // ghost in this room, or NULL
    struct Hunter* hunters[MAX_ROOM_OCCUPANCY]; // hunters that are currently in this room, limited to MAX_ROOM_OCCUPANCY
    int hunter_count; // number of hunters in the room
    bool is_exit; // true if this room is the exit/van
    EvidenceByte evidence;// evidence bitmask currently in the room
    sem_t mutex;
};

// implementation for RoomNode
struct RoomNode {
    struct Room* room; // room this node represents
    struct RoomNode* next; // next node down the stack
};

// implementation for RoomStack
struct RoomStack {
    // just needs to hold a pointer to the room at the top of the stack
    struct RoomNode* top;
};

// ------ HUNTER STRUCT IMPLEMENTATION ------

struct Hunter { 
    char name[MAX_HUNTER_NAME]; // hunter name
    int id; // id for logging, etc.
    struct Room* current_room; // where the hunter is right now
    struct CaseFile* case_file; // shared case file in the house
    enum EvidenceType device; // current equipment
    struct RoomStack path; // breadcrumb stack from last visit to exit
    int fear; // current fear level
    int boredom; // current boredom level
    bool returning_to_van; // true if folliwing breadcrumbs back to exit
    bool has_exited; // true once the hunter has left the simulation
    enum LogReason exit_reason; // why the hunter exited
    bool running; // used byu hunter thread / loop control flow
};

// ------ GHOST STRUCT IMPLEMENTATION ------

// Implement here based on the requirements, should be allocated to the House structure
struct Ghost {
    int id; // ghost id
    enum GhostType type; // ghost type
    struct Room* current_room; // room the ghost is currently in
    int boredom; // current boredom level
    bool has_exited; // true once the ghost has left the simulation
    bool running; //used by the ghost's thread loop
};

// ------ HOUSE STRUCT IMPLEMENTATION ------

// Can be either stack or heap allocated
struct House {

    // rooms
    struct Room rooms[MAX_ROOMS]; // all rooms in the simulation
    int room_count; // number of rooms populated
    struct Room* starting_room; // Needed by house_populate_rooms, but can be adjusted to suit your needs.

    // hunters
    struct Hunter* hunters; // dynamic array of hunters
    int hunter_count; // how many hunters currently in array
    int hunter_capacity; // current capacity of the hunter array

    // shared data
    struct CaseFile case_file; // shared evidence accross all hunters
    struct Ghost ghost; // single ghost in the house
};

/* The provided `house_populate_rooms()` function requires the following functions.
   You are free to rename them and change their parameters and modify house_populate_rooms()
   as needed as long as the house has the correct rooms and connections after calling it.
*/

// ------ EVIDENCE FUNCTIONS ------
void evidence_set(EvidenceByte* mask, enum EvidenceType type);
void evidence_clear(EvidenceByte* mask, enum EvidenceType type);
bool evidence_has(EvidenceByte mask, enum EvidenceType type);

// ------ ROOMSTACK FUNCTIONS ------
void roomstack_init(struct RoomStack* stack);
void roomstack_push(struct RoomStack* stack, struct Room* room);
struct Room* roomstack_pop(struct RoomStack* stack);
void roomstack_clear(struct RoomStack* stack);

// ------ ROOM FUNCTIONS ------
void room_init(struct Room* room, const char* name, bool is_exit);
void room_connect(struct Room* a, struct Room* b);  // Bidirectional connection
void room_add_evidence(struct Room* room, enum EvidenceType type);

void room_add_hunter(struct Room* room, struct Hunter* hunter);
void room_remove_hunter(struct Room* room, struct Hunter* hunter);

// ------ HOUSE FUNCTIONS ------
void house_init(struct House* house);
void house_cleanup(struct House* house);

// ------ HUNTER COLLECTION FUNCTIONS ------
void hunters_array_init(struct House* house);
void hunters_array_append(struct House* house, const struct Hunter* src);
void hunters_array_cleanup(struct House* house);

// ------ HUNTER FUNCTIONS ------
void hunter_init(struct Hunter* hunter,
                 const char* name,
                 int id,
                 struct Room* start_room,
                 struct CaseFile* case_file);
void hunter_cleanup(struct Hunter* hunter);

// ------ ONE TURN HUNTER BEHAVIOU R ------
void hunter_take_turn(struct Hunter* hunter);

// ------ HUNTER THREAD ENTRY ------
void* hunter_thread(void* arg);

// ------ GHOST FUNCTIONS ------
void ghost_init(struct Ghost* ghost, struct House* house);
void ghost_cleanup(struct Ghost* ghost);

// ------ ONE TURN GHOST BEHAVIOUR ------
void ghost_take_turn(struct Ghost* ghost);

// ------ GHOST THREAD ENTRY ------
void* ghost_thread(void* arg);

// ------ CASEFILE FUNCTIONS ------
void casefile_init(struct CaseFile* case_file);
void casefile_add_evidence(struct CaseFile* case_file, enum EvidenceType type);

#endif // DEFS_H
