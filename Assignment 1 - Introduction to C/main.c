#include <stdio.h>

// These are defined values.
// They do not reserve memory like a variable.
// Instead, the first phase of building - "pre-processing"
// Will essentially find-and-replace with what is written to the right.
// You should define some yourself to avoid "magic numbers",
// unchanging numbers that might need explanation or appear multiple times.
// It's a bit like commenting the value.
#define MAX_ENTRIES 16
#define C_OK  0
#define C_ERR_EMPTY_ARRAY  -1
#define C_ERR_INVALID_EMF  -2
#define C_ERR_INVALID_ROOM -3

// My defined values
#define C_EMPTY_ARRAY_SLOT -4
#define C_ERR_FULL_ARRAY -5

// These are "forward declarations".
// It tells the rest of the code to expect to find a function
// that works like this somewhere once we compile and link our code.
// We will NOT put the body of the function here, to keep things clean.
// Instead, we will leave this forward declaration untouched, 
// and define the functions in another file: `readings.c`.
// These are like promises; "When I link other files, you'll find them"
int get_entries(int ids[], float readings[]);
int print_entries(int ids[], float readings[], int size);
int sort_entries(int ids[], float readings[], int size);
int find_max_index(float readings[], int size);
int invalid_room(int id);
int invalid_reading(float reading);

// My declared functions
void pop_int_array(int array[], int size, int x);
void pop_float_array(float array[], int size, int x);

int main(void) {
  // Define your variables and call the functions from readings.c here

  // create global arrays for ids and readings and populate them with C_ERR_EMPTY_ARRAY
  // so each spot can be checked if it is empty
  int ids[MAX_ENTRIES];
  float readings[MAX_ENTRIES];
  // integer to store resulting size from user entries
  int enteredSize;

  // populate arrays with C_ERR_EMPTY_ARRAY_SLOT value
  pop_int_array(ids, MAX_ENTRIES, C_EMPTY_ARRAY_SLOT);
  pop_float_array(readings, MAX_ENTRIES, C_EMPTY_ARRAY_SLOT);

  // call get_entries and set resulting size to enteredSize
  enteredSize = get_entries(ids, readings);

  // check if arrays are full and the user tried to add a new entry
  // print error message and quit program without completing if so
  if (enteredSize < 0) {
    printf("Max capacity reached, exiting.\n");
    return 0;
  }

  // print, sort, print
  print_entries(ids, readings, enteredSize);
  sort_entries(ids, readings, enteredSize);
  print_entries(ids, readings, enteredSize);
  
  return 0;
}
