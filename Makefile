CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2 -Iinclude
SRC      := $(wildcard src/*.cpp) $(wildcard src/commands/*.cpp)
OBJ      := $(SRC:.cpp=.o)

minigit: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) minigit
.PHONY: clean
