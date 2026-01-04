Program Description:
- small C program that manages rooms and ghosts inside of buildings
- you can load some sample data, print information about ghosts, rooms, and buildings
- you can also run a test function which I have omitted in my code, so it does not do anything
  besides print a few lines of text that were originally included with the base code
  
Instructions for compiling and executing:
1. Open a terminal and navigate to the correct directory (should comtain this README.txt file)
   along with the other program files
2. Use the command:
   gcc -Wall main.c ghost.c room.c defs.h building.c -o a4
3. To run the program use the command:
   ./a4
     or
   valgrind ./a4 (if you want to view allocs, frees, and leaks (there should be none))
   inside of the directory containing a4

Citations:
1. course material (text & assignment spec)
2. valgrind documentation