COMP2401 Final Project Ghost Hunting Simulator

Instructions for compiling and executing:
	1. navigate to directory which contains project files in a terminal
	2. run command: make
	3. you will see some commands be automatically run, using gcc -Wall to compile the files
	4. now you can run either of the below commands
		./ghost_hunt OR make valgrind
		run "make valgrind" if you wish to valgrind the assignment to check for memory leaks
	5. follow the prompts in the terminal
	6. when the program is done executing, some logs will be produced in the project directory
	7. to clean up all created files from the point where you executed the "make" command, run the command: make clean

Files:
	main.c - coordinates initialization, user input, thread creation, and final results of the simulation
	defs.h - forward declarations + constants
	helpers.h - spec provided helpers header file
	helpers.c - spec provided helpers C file
	room.c - implements room behaviours including connections, evidence placement, and thread-safe hunter/ghost occupancy
	hunter.c - defines hunter initialization, movement, evidence collection, fear/boredom logic, and threaded behaviour
	house.c - manages overall house setup, dynamic hunter storage, and high-level cleanup
	ghost.c - implements ghost initialization, haunting actions, movement, and threaded behaviour
	casefile.c - handles case file evidence management and ghost-solved detection
	Makefile - builds all components, manages object compilation, linking, and cleanup targets for easy use

Sources:
	- Course textbook
	- Course slides
	- C documentation
	- Valgrind documentation