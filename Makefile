CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2 -Iinclude
ifeq ($(OS),Windows_NT)
LDFLAGS  := -static
endif
SRC      := $(wildcard src/*.cpp) $(wildcard src/commands/*.cpp)
OBJ      := $(SRC:.cpp=.o)

minigit: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) minigit
.PHONY: clean
