#!/bin/bash
# Knight's Quest - Script khởi động tự động (GUI version)
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Kiểm tra g++
if ! command -v g++ &>/dev/null; then
    echo "[!] Chua co g++. Dang cai..."
    sudo apt-get update -qq && sudo apt-get install -y g++
fi

# Kiểm tra SFML
if ! pkg-config --exists sfml-graphics 2>/dev/null; then
    echo "[!] Chua co SFML. Dang cai..."
    sudo apt-get install -y libsfml-dev
fi

# Compile GUI nếu cần
if [ ! -f knight_quest_gui ] || [ knight_quest_gui.cpp -nt knight_quest_gui ]; then
    echo "[*] Dang bien dich GUI..."
    g++ -std=c++17 -O2 -o knight_quest_gui knight_quest_gui.cpp \
        $(pkg-config --cflags --libs sfml-graphics sfml-window sfml-system)
    echo "[*] Bien dich thanh cong!"
fi

echo "[*] Khoi dong Knight's Quest (GUI)..."
./knight_quest_gui
