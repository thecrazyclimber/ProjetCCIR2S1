CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
LIBS     = -lsfml-graphics -lsfml-window -lsfml-system -pthread
SRC      = $(wildcard *.cpp)
OBJ      = $(SRC:.cpp=.o)
EXE      = simulateur

$(EXE): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(EXE)
