#include <stdio.h>

// Read `main.c` for information about these forward declarations.
// Do NOT define the functionality here, but instead, define them below.
#define MAX_ENTRIES 16
#define C_OK  0
#define C_ERR_EMPTY_ARRAY  -1
#define C_ERR_INVALID_EMF  -2
#define C_ERR_INVALID_ROOM -3

// My defined values
#define C_EMPTY_ARRAY_SLOT -4
#define C_ERR_FULL_ARRAY -5

// Do *not* place your function implementations right here; these are
// forward declarations, and are intended to tell the rest of the code
// that these functions will be found. It means we do not have to worry
// about the order that our functions are written in.
// You can use these "prototypes" or "signatures", and copy-paste them to 
// write your functions below, similar to the broken "sort_entries" function.
int get_entries(int ids[], float readings[]);
int print_entries(int ids[], float readings[], int size);
int sort_entries(int ids[], float readings[], int size);
int find_max_index(float readings[], int size);
int invalid_room(int id);
int invalid_reading(float reading);

// My declared functions
void pop_int_array(int array[], int size, int x);
void pop_float_array(float array[], int size, int x);

// ---------- FUNCTION DEFENITIONS BELOW ----------

// GET ENTRIES
int get_entries(int ids[], float readings[]) {
  // counter to keep track of how many entries there have been
  int c = 0;
  // while loop will run until arrays are filled or user exits using -1 -1
  // using infinite loop so it can be explicitly decided when to  break
  while (1) {
    // variables to store id and emf values
    int id;
    float emf;
    // get id and emf values through scanf call
    // check that 2 values were read and stored
    printf("Enter a Room ID and EMF (-1 -1 to quit): ");
    if (scanf("%d %f", &id, &emf) == 2) {
      // check if user entered -1 -1
      if (id == -1 && emf == -1) {
	break;
      }
      // check if arrays have reached max capacity
      if (c >= MAX_ENTRIES) {
	return C_ERR_FULL_ARRAY; // main will print and exit
      }
      // check invalid id
      if (invalid_room(id) != C_OK) {
	printf("Invalid room ID: %d\n", id);
	continue; // re prompt user
      }
      // check invalid emf
      if (invalid_reading(emf) != C_OK) {
	printf("Invalid EMF value: %f\n", emf);
	continue; // re prompt user
      }
      // once verified valid id & emf values, add to arrays and increase count by 1
      ids[c] = id;
      readings[c] = emf;
      c++;
    }
    else {
      // if 2 values were not read and stored
      printf("Invalid input.\n");
      // clear buffer so code does not get stuck in infinite loop
      int character;
      while ( (character = getchar()) != '\n' && character != EOF) {}
    }
  }
  // return the number of elements in the arrays entered by the  user
  return c;
}

// SORT ENTRIES
int sort_entries(int ids[], float readings[], int size) {
  
  // check for empty array
  if (size <= 0) {
    return C_ERR_EMPTY_ARRAY;
  }

  // deep copies creation
  int idsCop[size];
  float readingsCop[size];
  for (int i = 0; i < size; i++) {
    idsCop[i] = ids[i];
    readingsCop[i] = readings[i];
  }

  for (int j = 0; j < size; j++) {
    // find max index
    int idx;
    idx = find_max_index(readingsCop, size);

    // propogate error from find_max_index
    if (idx < 0) {
      return idx;
    }

    // put max index in right place in both arrays
    readings[j] = readingsCop[idx];
    ids[j] = idsCop[idx];

    // mark used elements
    readingsCop[idx] = C_EMPTY_ARRAY_SLOT;
    idsCop[idx] = C_EMPTY_ARRAY_SLOT;
  }

  // success flag
  return C_OK;
}

// PRINT ENTRIES
int print_entries(int ids[], float readings[], int size) {
  
  // set size to true size
  //size = get_real_size_int(ids);

  // header
  printf("\nRoom ID    EMF\n");
  printf("--------   ------\n");

  // each entry
  for (int i = 0; i < size; i++) {
    printf("%-9d  %.2f\n", ids[i], readings[i]);
  }

  // footer
  printf("--------   ------\n");
  printf("Total Entries: %d\n\n", size);

  return 0;
}

// POPULATE ARRAYS WITH INITIAL VALUE x
void pop_int_array(int array[], int size, int x) {
  for (int i = 0; i < size; i++) {
    array[i] = x;
  }
}

void pop_float_array(float array[], int size, int x) {
  for (int i = 0; i < size; i++) {
    array[i] = x;
  }
}

// CHECK FOR INVALID ID AND EMF
int invalid_room(int id) {
  if (id >= 13300000 && id <= 13379999) {
    return C_OK;
  }
  else {
    return C_ERR_INVALID_ROOM;
  }
}

int invalid_reading(float reading) {
  if (reading >= 0.0 && reading <= 5.0) {
    return C_OK;
  }
  else {
    return C_ERR_INVALID_EMF;
  }
}

// FIND MAX INDEX
int find_max_index(float readings[], int size) {
  // variable for maxIndex
  int maxIndex = 0;

  // error check (array isnt empty)
  if (size <= 0) {
    return C_ERR_EMPTY_ARRAY;
  }

  // find the max index
  for (int i = 0; i < size; i++) {
    if (readings[i] > readings[maxIndex]) {
      maxIndex = i;
    }
  }
    
  return maxIndex;
}
