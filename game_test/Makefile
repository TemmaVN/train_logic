CXX       = g++
CXXFLAGS  = -std=c++17 -O2 -Wall -Wextra

# Terminal version (ncurses)
TGT_TERM  = knight_quest
SRC_TERM  = knight_quest.cpp
LDFLAGS_T = -lncurses

# GUI version (SFML)
TGT_GUI   = knight_quest_gui
SRC_GUI   = knight_quest_gui.cpp
LDFLAGS_G = $(shell pkg-config --libs sfml-graphics sfml-window sfml-system)
CFLAGS_G  = $(shell pkg-config --cflags sfml-graphics)

all: gui

gui: $(TGT_GUI)

$(TGT_GUI): $(SRC_GUI)
	$(CXX) $(CXXFLAGS) $(CFLAGS_G) -o $@ $< $(LDFLAGS_G)

terminal: $(TGT_TERM)

$(TGT_TERM): $(SRC_TERM)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS_T)

run: gui
	./$(TGT_GUI)

run-terminal: terminal
	./$(TGT_TERM)

clean:
	rm -f $(TGT_GUI) $(TGT_TERM)

.PHONY: all gui terminal run run-terminal clean
