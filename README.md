# RPG Core Butano v13 — Mã nguồn đã dọn sạch

Đây là **bản nguồn tối giản, giữ nguyên cấu trúc build của v12**, chỉ bỏ
các file không dùng trong quy trình build/chạy game. **Bản v12 gốc không bị xóa hay ghi đè.**

## Danh sách giữ lại

| Vị trí | Lý do giữ |
|---|---|
| `Makefile` | Build Butano/GBA |
| `src/` và `include/` | Gameplay, lưới collision, dialog, font mapping |
| `graphics/` | Đúng 18 cặp BMP/JSON được mã nguồn C++ tham chiếu; **không xóa bất kỳ asset game nào** |
| `maps/ktx_inside_collision.txt` | Dữ liệu collision chỉnh sửa được |
| `tools/generate_collision.py` | Makefile chạy để tạo `include/rpg_collision_data.h` trước mỗi build |
| `font/vfont.gif`, `font/vfont_project.json` | Nguồn gốc glyph tiếng Việt, dùng để sửa font sau này |
| `tools/generate_dialog_font.py` | Tạo lại font BMP và header từ `font/` khi chỉnh font |
| `tests/` | Kiểm tra gameplay logic, cấu trúc asset, Unicode và khoảng cách dialog |

**Đã bỏ:** 8 ảnh preview trong `docs/`, 25 bản sao tư liệu trong
`reference/`, các script chỉ phục vụ preview/debug asset, và bộ chuyển đổi
asset ban đầu không còn đầu vào. Các đầu ra BMP/JSON đã chuyển đổi vẫn giữ
nguyên trong `graphics/`.

## Điều khiển & demo

| Phím | Khám phá | Hội thoại |
|---|---|---|
| D-pad | Đi 16 px theo tile, có animation, không đi chéo | Khóa |
| A | Đứng sát và quay về NPC Cố Vấn để tương tác | Hiện hết chữ, tiếp trang |
| B | — | Đóng hội thoại |
| SELECT | Bật/tắt vùng collision | Tắt để giảm sprite |

Nhân vật 16×32 (9 frame dọc), chân collision 16×16, offset **X = −13 px,
Y = −6 px** (giữ v12). NPC Cố Vấn: tile `(8,11)`. Người chơi ở `(8,10)`.
Avatar bên phải được lật ngang, bảng tên căn giữa và nội dung chữ chừa khoảng
an toàn trước nút A. Mảng `demo_pages[]` ở `src/main.cpp` điều khiển 5 trang
hội thoại; `src/dialogsystem.cpp` là hệ thống thoại chung.

## Build

Yêu cầu **Butano**, **devkitARM/devkitPro**, Python cho bộ sinh collision.
Đặt Butano cạnh thư mục dự án hoặc truyền `LIBBUTANO`:

```bash
cd RPGCore_Butano
make clean LIBBUTANO=/duong-dan/butano/butano
make -j4 LIBBUTANO=/duong-dan/butano/butano
```

`Makefile` gọi `tools/generate_collision.py` trước khi build. Nếu chỉnh font
`font/vfont.gif` hoặc `font/vfont_project.json`, chạy:

```bash
python3 tools/generate_dialog_font.py
make clean LIBBUTANO=/duong-dan/butano/butano
make -j4 LIBBUTANO=/duong-dan/butano/butano
```

Lưu ý: `tools/generate_dialog_font.py` cần Pillow. Các BMP/JSON khác là
asset đã chuyển đổi; chỉnh trực tiếp bằng công cụ đồ họa phù hợp nếu cần.

## Test không cần Butano

```bash
bash tests/run_tests.sh
```

Các test host kiểm tra collision, UTF-8, font, asset 4bpp, nameplate và
khoảng cách của nút A. **Chưa thể khẳng định ROM chạy trên phần cứng GBA:**
không có Butano/devkitARM trong môi trường tạo bản này.
