#include "defs.h"

// Static declares that this function can only be found in this file and not during linking
static void print_menu(int* choice);
static void read_line(char *str, int n);

int main(void) {
  RoomCollection  rooms   = { .size = 0 };
  EntryCollection entries = { .size = 0 };

  int run = 1;
  while (run) {
    int choice;
    print_menu(&choice);

    switch (choice) {
      
    case 0:
      run = 0;
      break;
    case 1:
      load_sample(&rooms, &entries);
      break;
    case 2:
      printf("%-32s%-10s\t%s\t%s\n", "Room", "Timestamp", "Type", "Value");
      for (int i = 0; i < entries.size; i++) {
	entry_print(&entries.entries[i]);
      }
      break;
    case 3:
      for (int i = 0; i < rooms.size; i++) {
	room_print(&rooms.rooms[i]);
	printf("\n");
      }
      break;
    case 4:
      printf("== Adding New Room.\n");
      char name[MAX_STR];
      printf("Enter a room name: ");
      read_line(name, sizeof(name));
      
      int r = rooms_add(&rooms, name);
      if (r == C_ERR_OK) {printf("Added Room %s\n", name);}
      else if (r == C_ERR_DUPLICATE) { printf("Error: Duplicate Room\n"); }
      else if (r == C_ERR_FULL_ARRAY) { printf("Error: Full Array\n"); }
      else { printf("Error %d\n", r); }
      
      break;
    case 5:
      printf("== Adding New Entry.\n");
      char name2[MAX_STR];
      printf("Room name: ");
      read_line(name2, sizeof(name2));
      
      Room *room = rooms_find(&rooms, name2);
      if (!room) {
	printf("Error: Room '%s' not found, add it first.\n", name2);
	break;
      }

      int timestamp;
      int type;

      printf("Timestamp (int): ");
      if (scanf("%d", &timestamp) != 1) {
	while (getchar() != '\n');
	printf("Invalid timestamp.\n");
	break;
      }

      printf("Type (1=TEMP, 2=DB, 3=MOTION): ");
      if (scanf("%d", &type) != 1) {
	while (getchar() != '\n');
	printf("Invalid type.\n");
	break;
      }

      ReadingValue val;

      if (type == TYPE_TEMP) {
	
	float t;
	printf("Temperature (float): ");
	if (scanf("%f", &t) != 1) {
	  while (getchar() != '\n');
	  printf("Invalid temp.\n");
	  break;
	}
	while (getchar() != '\n');
	val.temperature = t;
	
      } else if (type == TYPE_DB) {
	
	int db;
	printf("dB (int): ");
	if (scanf("%d", &db) != 1) {
	  while (getchar() != '\n');
	  printf("Invalid dB.\n");
	  break;
	}
	while (getchar() != '\n');
	val.decibels = db;
      } else if (type == TYPE_MOTION) {
	int left;
	int fwd;
	int right;
	printf("Motion L F R (0/1): ");
	if (scanf("%d%d%d", &left, &fwd, &right) != 3) {
	  while (getchar() != '\n');
	  printf("Invalid motion.\n");
	  break;
	}
	
	if (left) {
	  val.motion[0] = (unsigned char)(1);
	} else {
	  val.motion[0] = (unsigned char)(0);
	}

	if (fwd) {
	  val.motion[1] = (unsigned char)(1);
	} else {
	  val.motion[1] = (unsigned char)(0);
	}
	
	if (right) {
	  val.motion[2] = (unsigned char)(1);
	} else {
	  val.motion[2] = (unsigned char)(0);
	}
	
      } else {
	printf("Invalid type.\n");
	break;
      }

      int r2 = entries_create(&entries, room, type, val, timestamp);
      if ( r2 == C_ERR_OK) {printf("Added entry successfully\n");}
      else if (r2 == C_ERR_FULL_ARRAY) { printf("Error: Full Array"); }
      else if (r2 == C_ERR_INVALID) { printf("Error: Invalid Type\n"); }
      else { printf("Error: %d\n", r2); }
      
      break;
    case 6:
      printf("Value of loader_test_order is %d\n", loader_test_order(&entries, 0));
      break;
    case 7:
      printf("Value of loader_test_rooms is %d\n", loader_test_rooms(&entries, &rooms, 0));
     
    } // end of switch
  }
  
  return 0;
}

static void print_menu(int* choice) {
  int c = -1;
  int rc = 0;
  const int num_options = 7;

  printf("\nMAIN MENU\n");
  printf("  (1) Load sample data\n");
  printf("  (2) Print entries\n");
  printf("  (3) Print rooms\n");
  printf("  (4) Add room\n");
  printf("  (5) Add entry\n");
  printf("  (6) Test order\n");
  printf("  (7) Test room entries\n");
  printf("  (0) Exit\n\n");

  do {
    printf("Please enter a valid selection: ");
    // Check if they entered a non-integer
    rc = scanf("%d", &c);
    while (getchar() != '\n');
  } while (rc < 1 || c < 0 || c > num_options);

  *choice = c;
}

static void read_line(char *str, int n) {

  if (fgets(str, n, stdin) != NULL) {
    int len = 0;
    while (str[len] != '\0') {
      if (str[len] == '\n') {
	str[len] = '\0';
	break;
      }
      len++;
    }
  } else {
    // fgets failed, make syre string is empty
    str[0] = '\0';
  }
}
