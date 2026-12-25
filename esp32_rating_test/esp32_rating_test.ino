// Chương trình thử nút đánh giá: bấm nút nào thì đèn đó sáng.
// Nút: GPIO 32, 25, 27 (nối xuống GND). Đèn: GPIO 18 (xanh dương), 21 (vàng), 22 (xanh lá).
const int BUTTONS[3] = {32, 25, 27};
const int LEDS[3] = {18, 21, 22};
const char* NAMES[3] = {"Khong hai long (xanh duong)", "Binh thuong (vang)", "Hai long (xanh la)"};
const int BOARD_LED = 2;
const unsigned long DEBOUNCE_MS = 30;

bool stableState[3];
bool lastRead[3];
unsigned long changedAt[3];

void setup() {
  Serial.begin(115200);
  pinMode(BOARD_LED, OUTPUT);
  for (int i = 0; i < 3; i++) {
    pinMode(BUTTONS[i], INPUT_PULLUP);
    pinMode(LEDS[i], OUTPUT);
    digitalWrite(LEDS[i], LOW);
    stableState[i] = lastRead[i] = digitalRead(BUTTONS[i]);
    changedAt[i] = 0;
  }
  // Báo đã nạp xong: đèn D2 nháy 3 lần, rồi lần lượt bật từng đèn ngoài để kiểm tra dây đèn.
  for (int k = 0; k < 3; k++) {
    digitalWrite(BOARD_LED, HIGH); delay(150);
    digitalWrite(BOARD_LED, LOW); delay(150);
  }
  for (int i = 0; i < 3; i++) {
    digitalWrite(LEDS[i], HIGH); delay(400);
    digitalWrite(LEDS[i], LOW);
  }
  Serial.println("READY rating-test");
}

void loop() {
  unsigned long now = millis();
  for (int i = 0; i < 3; i++) {
    bool r = digitalRead(BUTTONS[i]);
    if (r != lastRead[i]) { lastRead[i] = r; changedAt[i] = now; }
    if (r != stableState[i] && now - changedAt[i] >= DEBOUNCE_MS) {
      stableState[i] = r;
      bool pressed = (r == LOW);
      digitalWrite(LEDS[i], pressed ? HIGH : LOW);
      if (pressed) { Serial.print("BTN "); Serial.print(i + 1); Serial.print(" - "); Serial.println(NAMES[i]); }
    }
  }
  // Nhịp tim: đèn D2 chớp ngắn mỗi 2 giây = chương trình đang chạy.
  digitalWrite(BOARD_LED, (now % 2000) < 60 ? HIGH : LOW);
}
