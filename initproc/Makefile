TARGET = initproc

SRC = src/

CFLAGS  := -Iinclud1e -Os -g 
LDFLAGS := -static 

CPPSRC := $(wildcard $(SRC)*.cpp)
CPPSRC := $(CPPSRC) $(wildcard $(SRC)*.c)

OBJ := $(patsubst src/%.cpp, build/%.o, $(CPPSRC))
OBJ := $(patsubst src/%.c, build/%.o, $(OBJ))

.PHONY: clean

$(TARGET): build $(OBJ)
	gcc $(OBJ) $(LDFLAGS) -o $(TARGET)
	
clean:
	rm $(OBJ)

build/%.o: src/%.cpp
	g++ $(CFLAGS) -c $< -o $@

build/%.o: src/%.c
	gcc $(CFLAGS) -c $< -o $@

build:
	mkdir build