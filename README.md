# Hệ thống đèn giao thông STM32

Firmware mô phỏng điều khiển đèn giao thông cho hai tuyến đường trên bo **NUCLEO-F103RB**. Chương trình hỗ trợ chế độ tự động, điều khiển bằng tay và chỉnh thời gian đèn; LCD 16×2 hiển thị trạng thái cùng dữ liệu nhiệt độ, độ ẩm từ cảm biến DHT20.

## Chức năng

- Điều khiển hai module đèn theo chu kỳ đỏ, xanh và vàng; hiển thị thời gian đếm ngược trong chế độ tự động.
- Chuyển pha bằng nút nhấn hoặc đặt cả hai tuyến về đỏ trong chế độ bằng tay.
- Điều chỉnh thời gian từng màu và kiểm tra điều kiện **đỏ = xanh + vàng** trước khi áp dụng.
- Đọc nhiệt độ, độ ẩm qua DHT20; hiển thị thông tin trên LCD I2C.
- Sử dụng bộ lập lịch hợp tác, bộ định thời phần mềm và bộ lọc chống dội nút nhấn.

Đây là firmware cho mô hình học tập; cần kiểm định phần cứng và phần mềm phù hợp trước khi sử dụng trong hệ thống giao thông thực tế.

## Phần cứng và kết nối

- Bo NUCLEO-F103RB hoặc mạch dùng STM32F103RBTx, cùng bộ nạp ST-LINK.
- Hai module đèn giao thông điều khiển bằng hai tín hiệu A/B mỗi module.
- Bốn nút nhấn, LCD 16×2 giao tiếp I2C và cảm biến DHT20.
- Nguồn, dây nối và các linh kiện phụ trợ phù hợp với từng module.

| Tín hiệu | Chân STM32 | Chức năng |
| --- | --- | --- |
| TL1_A, TL1_B | PB3, PB5 | Điều khiển đèn tuyến 1 |
| TL2_A, TL2_B | PB4, PB10 | Điều khiển đèn tuyến 2 |
| BTN_1 | PA8 | Chuyển chế độ |
| BTN_2 | PA9 | Chuyển pha / tăng giá trị |
| BTN_3 | PC7 | Bật cả hai đèn đỏ / giảm giá trị |
| BTN_4 | PB6 | Xác nhận / trở về tự động |
| I2C1 SCL, SDA | PB8, PB9 | Kết nối LCD và DHT20 chung bus I2C |
| USART2 TX, RX | PA2, PA3 | Giao tiếp UART, cấu hình 115200 baud, 8N1 |
| USER_LED1, USER_LED2 | PA5, PC9 | LED người dùng |

Các nút được cấu hình kéo lên nội và mặc định nhận mức thấp khi nhấn. DHT20 dùng địa chỉ I2C 7-bit `0x38`; LCD được dò ưu tiên tại `0x27`, `0x3F` và `0x3E`. Kiểm tra nguồn, mức điện áp và điện trở kéo lên I2C theo module thực tế.

Mã điều khiển module đèn hiện dùng các tổ hợp sau (A là bit cao):

| A | B | Trạng thái |
| --- | --- | --- |
| 0 | 0 | Tắt |
| 1 | 0 | Xanh |
| 0 | 1 | Vàng |
| 1 | 1 | Đỏ |

Hằng số `TL_CODE_*` trong `Core/Inc/traffic_light.h` quyết định ánh xạ thực tế; cần đối chiếu với module đang dùng. Phần chú thích bảng trong tệp này hiện ghi thứ tự xanh/vàng khác với giá trị hằng số.

## Cài đặt và chạy

1. Cài **STM32CubeIDE** và kết nối bo qua ST-LINK. Dự án được cấu hình cho STM32CubeIDE, STM32CubeMX 6.3.0 và gói STM32Cube FW_F1 V1.8.7; mã HAL/CMSIS cần thiết đã có trong thư mục `Drivers/`.
2. Trong STM32CubeIDE, chọn **File → Import → General → Existing Projects into Workspace**, chọn thư mục gốc của dự án và import dự án `btl`.
3. Kết nối các module theo bảng chân ở trên. Mở `btl.ioc` nếu cần xem hoặc chỉnh cấu hình ngoại vi.
4. Chọn dự án và dùng **Project → Build Project**. Sau khi biên dịch thành công, nạp và chạy bằng **Run** hoặc **Debug** qua ST-LINK.
5. Khi khởi động, LCD hiển thị kết quả quét I2C; các tác vụ ứng dụng được đăng ký sau khoảng 5 giây, sau đó hệ thống vào chế độ tự động.

Các tệp build như `Debug/btl.elf`, `Debug/btl.hex` và `Debug/btl.bin` được tạo trong cấu hình Debug; thư mục `Debug/` không được theo dõi bởi Git.

## Hướng dẫn sử dụng

### Chế độ tự động

Hệ thống bắt đầu với tuyến 1 đỏ, tuyến 2 xanh và lần lượt chuyển qua các pha:

```text
Đỏ 1 – Xanh 2 → Đỏ 1 – Vàng 2 → Xanh 1 – Đỏ 2 → Vàng 1 – Đỏ 2 → lặp lại
```

Thời gian mặc định là **đỏ 5 giây, vàng 2 giây, xanh 3 giây**. LCD hiển thị màu và số giây còn lại của mỗi tuyến; dòng còn lại hiển thị nhiệt độ và độ ẩm khi có dữ liệu hợp lệ. Nhấn **BTN_1** để chuyển sang chế độ bằng tay.

### Chế độ bằng tay

- **BTN_2:** chuyển lần lượt qua bốn pha như chu kỳ tự động.
- **BTN_3:** chuyển cả hai tuyến về đỏ; nhấn BTN_2 hoặc BTN_3 để quay về pha đỏ 1 – xanh 2.
- **BTN_4:** trở về chế độ tự động.
- **BTN_1:** chuyển sang chế độ chỉnh thời gian.

### Chỉnh thời gian

1. Lần lượt chỉnh đèn **đỏ → vàng → xanh**. Nhấn hoặc giữ **BTN_2** để tăng, **BTN_3** để giảm; giá trị chạy vòng từ 1 đến 99 giây.
2. Ở bước chỉnh đỏ và vàng, nhấn **BTN_1** hoặc **BTN_4** để chuyển sang màu tiếp theo.
3. Ở bước chỉnh xanh, nhấn **BTN_4** để kiểm tra và áp dụng; nhấn **BTN_1** để hủy và trở về tự động.

Bộ giá trị hợp lệ cần có thời gian đỏ từ 2 giây trở lên và `đỏ = xanh + vàng`. Nếu không hợp lệ, LCD báo lỗi, hệ thống giữ lại giá trị cũ và trở về tự động sau khoảng 2 giây. Các giá trị chỉnh chỉ được lưu trong RAM và trở về mặc định sau khi khởi động lại.

## Cấu trúc dự án

```text
Core/Inc/              Header của ứng dụng và cấu hình HAL
Core/Src/main.c        Khởi tạo ngoại vi, scheduler và vòng lặp chính
Core/Src/fsm*.c        Máy trạng thái tự động, bằng tay và chỉnh thời gian
Core/Src/traffic_light.c  Điều khiển hai module đèn
Core/Src/button.c      Đọc và chống dội nút nhấn
Core/Src/scheduler.c   Bộ lập lịch tác vụ
Core/Src/software_timer.c  Bộ định thời phần mềm
Core/Src/dht20.c       Giao tiếp cảm biến DHT20
Core/Src/lcd.c         Điều khiển LCD I2C
Core/Src/test.c        Các hàm kiểm tra phần cứng và quét I2C
Core/Startup/          Mã khởi động vi điều khiển
Drivers/               STM32 HAL và CMSIS
btl.ioc                Cấu hình STM32CubeMX
STM32F103RBTX_FLASH.ld Linker script cho bộ nhớ Flash
```

TIM2 tạo nhịp 10 ms cho scheduler. Các tác vụ đọc nút, cập nhật timer và máy trạng thái được lên lịch theo nhịp này; LCD được làm mới theo chu kỳ 100 ms và tác vụ DHT20 được gọi mỗi giây để luân phiên kích hoạt và đọc kết quả đo.

## Kiểm tra kết nối

- Nếu LCD không hiển thị, kiểm tra nguồn, SDA/SCL, địa chỉ I2C và loại bộ điều khiển LCD. Khi khởi động, hàm `I2C_Scan()` ghi tối đa 8 địa chỉ tìm thấy lên LCD.
- Nếu dòng cảm biến hiển thị `DHT20: Scanning`, kiểm tra kết nối và địa chỉ `0x38` của DHT20.
- Nếu màu đèn không khớp, kiểm tra dây A/B và các hằng số `TL_CODE_*`. Các hàm kiểm tra riêng nằm trong `Core/Src/test.c` và cần được gọi từ chương trình khi cần thử phần cứng.
- Nếu nút nhấn hoạt động ngược, kiểm tra mạch và cấu hình `BUTTON_ACTIVE_LOW` trong `Core/Inc/button.h`.
