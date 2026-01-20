# target
TARGET := project

# compilers
CC := clang
CXX := clang++

# directories
SRC_DIR := src
INCLUDE_DIR := include

# SystemC
SYSTEMC_HOME := /Users/hisha/Desktop/Documents/University/systemc-2.3.3
SYSTEMC_INC := $(SYSTEMC_HOME)/src
SYSTEMC_LIB := $(SYSTEMC_HOME)/build/src

# compiler flags
CFLAGS := -std=c17 -Wall -Wextra -I$(INCLUDE_DIR)

CXXFLAGS := -std=c++14 -Wall -Wextra \
            -I$(INCLUDE_DIR) -I$(SYSTEMC_INC)

# linker flags 
LDFLAGS := -L$(SYSTEMC_LIB) -lsystemc \
           -Wl,-rpath,$(SYSTEMC_LIB) -lm

# source files
C_SRC := $(SRC_DIR)/main.c
CPP_SRC := $(SRC_DIR)/sc_main.cpp

# object files
C_OBJ := $(C_SRC:.c=.o)
CPP_OBJ := $(CPP_SRC:.cpp=.o)
OBJS := $(C_OBJ) $(CPP_OBJ)

.PHONY: all project clean

# default
all: project

# explicit project target
project: $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LDFLAGS)

# compile C
$(SRC_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# compile C++
$(SRC_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# clean
clean:
	rm -f $(OBJS) $(TARGET)