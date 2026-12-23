# Điều khiển trên STM32F429I-Discovery

## Nạp game bằng STM32CubeIDE

Chọn **Run → Run Configurations… → STM32 C/C++ Application → TetrisProject** rồi nhấn **Run**. Cấu hình `TetrisProject.launch` nạp `Debug/TetrisProject.elf`. Nếu LCD trắng, kiểm tra tên dự án trong Console vì nút Run có thể chạy lại dự án trước đó. Khi Debug dừng ở `main`, nhấn **F8** để chương trình tiếp tục khởi tạo LCD.

## Đấu nút bấm

Dùng năm nút nhấn thường mở. Mỗi nút nối giữa chân GPIO tương ứng và GND chung. Firmware bật điện trở kéo lên nội và lọc dội 20 ms. Nút USER trên bo có cùng chức năng với PD2. LCD chỉ hiển thị.

| Nút | Trong ván | Menu chính và tạm dừng | Cài đặt | Kết thúc |
| --- | --- | --- | --- | --- |
| PE2 LEFT | Sang trái | Mục trước | Giảm âm | — |
| PE3 RIGHT | Sang phải | Mục tiếp | Tăng âm | — |
| PE4 TURN | Xoay | Xác nhận | Thử âm | Chơi lại |
| PE5 DROP | Giữ để rơi nhanh | — | — | — |
| PD2 PAUSE / BACK | Tạm dừng | Tiếp tục khi đang dừng | Quay lại | Về menu |

Chọn dòng độ khó và nhấn TURN để đổi giữa EASY, NORMAL và HARD. GPIO được khởi tạo trong Core/Src/buttons.c sau khi khởi tạo LCD.
