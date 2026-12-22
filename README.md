# ESP32 – Nút đánh giá mức độ hài lòng

Bộ 3 nút bấm có đèn, cắm USB vào máy POS. Khách bấm 1 trong 3 mức sau khi thanh toán để đánh giá nhân viên phục vụ.

## Linh kiện

| Linh kiện | Số lượng |
|---|---|
| ESP32 DevKit 30 chân (USB-C, chip USB CH340) | 1 |
| Cáp USB-C có truyền dữ liệu | 1 |
| Nút nhấn | 3 |
| LED 5 mm: đỏ, vàng, xanh lá | 3 |
| Điện trở 150Ω (dự phòng 100Ω, 47Ω) | 3 |
| Dây điện, chân cắm header 15 chân × 2 | 1 bộ |

## Nối dây

| Thiết bị | Chân ESP32 |
|---|---|
| Nút 1 – Không hài lòng | GPIO 25 |
| Nút 2 – Bình thường | GPIO 26 |
| Nút 3 – Hài lòng | GPIO 27 |
| Đèn đỏ | GPIO 19 |
| Đèn vàng | GPIO 21 |
| Đèn xanh lá | GPIO 22 |

```
GPIO 25/26/27 ──── [Nút] ──── GND
GPIO 19/21/22 ── [150Ω] ── (+ chân dài) LED (− chân ngắn) ── GND
```

- Nút dùng điện trở kéo lên bên trong ESP32, không cần điện trở ngoài.
- Đèn mờ thì hạ điện trở xuống 100Ω. Riêng đèn xanh lá có thể xuống 47Ω. Đèn đỏ, vàng không dùng dưới 100Ω.
- Không nối vào VIN, 3V3, EN.

## Chương trình thử (`esp32_rating_test`)

Kiểm tra dây nối, chưa kết nối POS.

- Khởi động: đèn D2 trên board nháy 3 lần, rồi lần lượt bật đèn đỏ → vàng → xanh lá.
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
