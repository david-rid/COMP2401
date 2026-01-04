COMPILER = gcc
COMPILER_FLAGS = -Wall -pthread
TARGET = ghost_hunt
SOURCES = main.c room.c hunter.c house.c helpers.c ghost.c casefile.c
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(COMPILER) $(COMPILER_FLAGS) -o $(TARGET) $(OBJECTS)

%.o: %.c defs.h helpers.h
	$(COMPILER) $(COMPILER_FLAGS) -c $<
	
clean:
	rm -f $(OBJECTS) $(TARGET) log_*.csv

valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(TARGET)