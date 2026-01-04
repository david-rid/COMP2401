#include "defs.h"
#include <stdio.h>
#include <stdlib.h>

/* A simple enumerator only used here for the menu options */
enum MenuOptions { LOAD_SAMPLE_DATA = 1, PRINT_GHOST_LIST, PRINT_BUILDING_ROOMS, RUN_TEST_FUNCTION, EXIT_PROGRAM };
enum MenuOptions print_menu();
int run_test_function();

int main(void) {
    Building building;
    enum MenuOptions choice;

    building_init(&building);

    do {
        choice = print_menu();

        switch (choice) {
            case LOAD_SAMPLE_DATA:
                building_load_sample(&building);
                break;
            case PRINT_GHOST_LIST:
                ghostlist_print(&building.ghosts);
                break;
            case PRINT_BUILDING_ROOMS:
                roomarray_print(&building.rooms);
                break;
            case RUN_TEST_FUNCTION:
                run_test_function();
                break;
            case EXIT_PROGRAM:
                printf("Exiting program.\n");
                break;
            default:
                printf("Invalid choice. Please try again.\n");
        }
    } while (choice != EXIT_PROGRAM);

    building_cleanup(&building);
    return 0;
}

enum MenuOptions print_menu() {
    int choice, valid = 0;
    printf("Menu:\n");
    printf("1. Load Sample Data\n");
    printf("2. Print Ghost List\n");
    printf("3. Print Building Rooms\n");
    printf("4. Run Your Test Function\n");
    printf("5. Exit\n");

    do {
      printf("Enter your choice (1-5): ");
      valid = scanf("%d", &choice);

      while (getchar() != '\n'); // Clear input buffer
    } while (!valid || choice < 1 || choice > 5);

    return (enum MenuOptions) choice;
}

int run_test_function() {
  printf("Running test function...\n");

  // This is a placeholder for your own test function.
  // If you wish, you can modify this however you like to 
  // test your code as you go.
  // We recommend including at least one test per section to ensure that
  // the basic functionality works one piece at a time and printing out
  // each test which passes or fails.

  printf("Test function completed.\n");

  return 0;

}
