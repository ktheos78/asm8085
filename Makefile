CXX=g++
CXXFLAGS=-Wall -Wextra -O2

TARGET = asm8085

SRC_DIR=./src
OBJ_DIR=./obj

OBJS=$(OBJ_DIR)/main.o $(OBJ_DIR)/classes.o

all: always $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

always:
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(TARGET)