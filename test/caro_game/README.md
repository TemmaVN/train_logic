# Cờ Caro — Gomoku (C++ / Win32)

Trò chơi Cờ Caro (5 quân liên tiếp) viết bằng **C++** với giao diện **Win32 API** (tương đương WinForm trên C++). Có bot AI có thể chơi tự động.

---

## Tính năng

| Tính năng | Chi tiết |
|---|---|
| Bàn cờ | 15×15, hiển thị nhãn hàng/cột |
| Chế độ chơi | Người vs Người · Người vs Bot |
| Bot AI | Minimax + Alpha-Beta Pruning |
| Độ khó bot | Dễ / Trung bình / Khó |
| Giao diện | Bàn cờ màu gỗ, quân cờ 3D, highlight nước cuối |
| Tính năng | Đi lại (Undo), Ván mới, Tỉ số, Đường thắng highlight |
| Phím tắt | `F2` = Ván mới · `Ctrl+Z` = Đi lại |

---

## Cách biên dịch (Windows)

### Yêu cầu
- **MinGW-w64** (g++ ≥ 10) — [tải tại winlibs.com](https://winlibs.com/)
- Hoặc **Visual Studio 2019/2022** với MSVC

### MinGW (khuyến nghị)

```bat
cd caro_game
mingw32-make
```

Hoặc biên dịch thủ công:

```bat
g++ -std=c++17 -O2 -mwindows main.cpp GameLogic.cpp Bot.cpp -lgdi32 -luser32 -lcomdlg32 -lcomctl32 -o CaRo.exe
```

### Visual Studio (MSVC)

1. Mở **Developer Command Prompt**
2. `cl /std:c++17 /O2 main.cpp GameLogic.cpp Bot.cpp /link /SUBSYSTEM:WINDOWS gdi32.lib user32.lib comdlg32.lib comctl32.lib /out:CaRo.exe`

---

## Cấu trúc project

```
caro_game/
├── main.cpp        — Cửa sổ Win32, vẽ giao diện, vòng message
├── GameLogic.h/cpp — Logic bàn cờ, kiểm tra thắng, lịch sử nước đi
├── Bot.h/cpp       — AI Minimax + Alpha-Beta Pruning
├── Makefile        — Build với MinGW
└── README.md
```

---

## Thuật toán Bot

Bot sử dụng **Minimax với Alpha-Beta Pruning**:

- **Đánh giá vị trí**: tính điểm theo các mẫu chuỗi quân (tam sống, tứ sống, v.v.)
- **Sinh nước đi**: chỉ xét ô trống trong vòng bán kính 2 quanh quân đã đặt (giảm không gian tìm kiếm)
- **Độ sâu tìm kiếm**: Dễ = 1, Trung bình = 3, Khó = 5

| Mẫu | Tên | Điểm |
|---|---|---|
| `XXXXX` | Năm liên | Thắng |
| `_XXXX_` | Tứ sống | 80 000 |
| `OXXXX_` | Tứ chết | 10 000 |
| `_XXX_` | Tam sống | 3 000 |
| `_XX_` | Nhị sống | 100 |

---

## Luật chơi

- Người chơi luân phiên đặt quân lên giao điểm của lưới
- Ai đặt **5 quân liên tiếp** (ngang / dọc / chéo) trước thì **thắng**
- Ván hoà khi bàn cờ đầy mà không ai thắng
