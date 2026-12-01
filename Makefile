CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g

server: main.cpp
	$(CXX) $(CXXFLAGS) -o server main.cpp

clean:
	rm -f server

.PHONY: clean