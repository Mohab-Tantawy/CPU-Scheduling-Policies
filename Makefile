CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

all: lab6

lab6: main.cpp
	$(CXX) $(CXXFLAGS) main.cpp -o lab6

clean:
	rm -f lab6

.PHONY: all clean
