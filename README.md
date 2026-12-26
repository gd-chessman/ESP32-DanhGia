# ESP32 – Nút đánh giá mức độ hài lòng

Bộ 3 nút bấm có đèn, cắm USB vào máy POS. Khách bấm 1 trong 3 mức sau khi thanh toán để đánh giá nhân viên phục vụ.

## Linh kiện

| Linh kiện | Số lượng |
|---|---|
| ESP32 DevKit 30 chân (USB-C, chip USB CH340) | 1 |
| Cáp USB-C có truyền dữ liệu | 1 |
| Nút nhấn | 3 |
| LED 5 mm: xanh dương, vàng, xanh lá | 3 |
| Điện trở 100Ω (đèn xanh dương), 150Ω (đèn vàng, xanh lá) | 1 + 2 |
| Dây điện, chân cắm header 15 chân × 2 | 1 bộ |

## Nối dây

| Thiết bị | Chân ESP32 |
|---|---|
| Nút 1 – Không hài lòng | GPIO 32 |
| Nút 2 – Bình thường | GPIO 25 |
| Nút 3 – Hài lòng | GPIO 27 |
| Đèn xanh dương – kết nối | GPIO 18 |
| Đèn vàng – mời đánh giá | GPIO 21 |
| Đèn xanh lá – bấm thành công | GPIO 22 |

```
GPIO 32/25/27 ──── [Nút] ──── GND
GPIO 18    ── [100Ω] ── (+ chân dài) LED xanh dương (− chân ngắn) ── GND
GPIO 21/22 ── [150Ω] ── (+ chân dài) LED vàng / xanh lá (− chân ngắn) ── GND
```

- Nút dùng điện trở kéo lên bên trong ESP32, không cần điện trở ngoài.
- Đèn mờ thì hạ điện trở xuống 100Ω. Đèn xanh lá và xanh dương có thể xuống 47Ω. Đèn vàng không dùng dưới 100Ω.
- Đèn xanh dương dùng 100Ω (47Ω thì quá chói). Vẫn chói thì tăng lên 150Ω, mờ thì hạ xuống 47Ω.
- Không nối vào VIN, 3V3, EN.

## Chương trình chính thức (`esp32_rating`)

Dùng với VietPOS Desktop. POS tự tìm thiết bị khi cắm USB, không cần chọn cổng.

**Đèn:** mỗi đèn một việc.

| Đèn | Sáng như nào |
|---|---|
| Xanh dương (GPIO 18) | Sáng liên tục: đã kết nối POS. Nháy: chưa kết nối được |
| Vàng (GPIO 21) | Nháy trong lúc chờ khách bấm |
| Xanh lá (GPIO 22) | Sáng 3 giây khi POS đã nhận đánh giá |

Khi cắm điện, cả 3 đèn nháy cùng lúc trong 3 giây rồi tắt để kiểm tra. Đèn D2 trên board sáng giống đèn xanh dương.

**Luồng:**
1. Thanh toán xong, POS gửi `ARM <mã đơn> 60`: đèn vàng nháy, mời khách bấm trong 60 giây.
2. Khách bấm 1 nút: đèn vàng tắt, ESP32 gửi `RATE <mã đơn> <1|2|3>`. Mỗi đơn chỉ nhận 1 lần bấm.
3. POS lưu đánh giá (mất mạng thì gửi bù sau) và trả `ACK <mã đơn>`: đèn xanh lá sáng 3 giây. Chưa có ACK thì ESP32 gửi lại mỗi 1,5 giây.
4. Khách không bấm: hết giờ thì đèn vàng tắt, ESP32 báo `EXPIRED <mã đơn>`. Đơn mới thay đơn đang chờ.

**Giao thức** (USB serial 115200, mỗi lệnh một dòng):

| Chiều | Lệnh | Trả lời / ý nghĩa |
|---|---|---|
| POS → ESP32 | `PING` | `PONG VIETPOS-RATING 1` |
| POS → ESP32 | `ARM <mã đơn> <giây>` | `ARMED <mã đơn>` |
| POS → ESP32 | `DISARM` | `DISARMED` |
| POS → ESP32 | `ACK <mã đơn>` | Ngừng gửi lại `RATE` |
| ESP32 → POS | `HELLO VIETPOS-RATING 1` | Khi khởi động. POS dùng dòng này để nhận ra thiết bị |
| ESP32 → POS | `RATE <mã đơn> <1\|2\|3>` | 1 = không hài lòng, 2 = bình thường, 3 = hài lòng |
| ESP32 → POS | `EXPIRED <mã đơn>` | Hết giờ chờ |
| ESP32 → POS | `ERR <lý do>` | Lệnh sai |

**Nhận diện thiết bị:** POS không gửi gì vào cổng lạ. POS khởi động lại board qua chân RTS rồi chờ dòng `HELLO`, nên không làm phiền máy in hay thiết bị USB-serial khác.

**Windows:** cài driver CH340 một lần. macOS đã có sẵn.

Nạp: thay `esp32_rating_test` bằng `esp32_rating` trong các lệnh bên dưới.

## Chương trình thử (`esp32_rating_test`)

Kiểm tra dây nối, chưa kết nối POS.

- Khởi động: đèn D2 trên board nháy 3 lần, rồi lần lượt bật đèn xanh dương → vàng → xanh lá.
- Giữ nút nào thì đèn tương ứng sáng.
- Mỗi lần bấm gửi qua USB serial (115200) dòng `BTN 1`, `BTN 2` hoặc `BTN 3`.
- Đèn D2 chớp ngắn mỗi 2 giây khi chương trình đang chạy.

### Nạp chương trình

Cần [Arduino CLI](https://arduino.github.io/arduino-cli/) và core `esp32:esp32`.

```bash
arduino-cli core install esp32:esp32
arduino-cli compile --fqbn esp32:esp32:esp32 esp32_rating_test
arduino-cli upload  --fqbn esp32:esp32:esp32 -p <cổng> esp32_rating_test
arduino-cli monitor -p <cổng> -c baudrate=115200
```

Xem cổng bằng `arduino-cli board list`. Trên macOS cổng có dạng `/dev/cu.usbserial-xxx`, trên Windows là `COMx`.
