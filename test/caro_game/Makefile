# ================================================================
# Makefile - Co Caro / Ubuntu + SFML
# Cai thu vien:  sudo apt install libsfml-dev
# Build:         make
# Run:           ./caro
# ================================================================

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
LDFLAGS  = -lsfml-graphics -lsfml-window -lsfml-system

TARGET  = caro
SOURCES = main.cpp GameLogic.cpp Bot.cpp
OBJECTS = $(SOURCES:.cpp=.o)

.PHONY: all clean run install-deps

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo "==> Build xong: ./$(TARGET)"

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: all
	./$(TARGET)

install-deps:
	sudo apt update && sudo apt install -y libsfml-dev

clean:
	rm -f $(OBJECTS) $(TARGET)

# Dependencies
main.o:      main.cpp GameLogic.h Bot.h
GameLogic.o: GameLogic.cpp GameLogic.h
Bot.o:       Bot.cpp Bot.h GameLogic.h
