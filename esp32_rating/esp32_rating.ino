// VietPOS – nút đánh giá mức độ hài lòng (bản chính thức).
// Giao tiếp với POS Desktop qua USB serial 115200, mỗi lệnh một dòng (kết thúc bằng \n).
//
// POS -> ESP32:
//   PING                    -> PONG VIETPOS-RATING 1
//   ARM <mã đơn> <giây>     -> ARMED <mã đơn>     (đèn vàng nháy mời khách bấm; lệnh mới thay lệnh cũ)
//   DISARM                  -> DISARMED           (tắt đèn, bỏ đơn đang chờ)
//   ACK <mã đơn>            -> (POS đã lưu: ngừng gửi lại RATE, đèn xanh lá sáng 3 giây)
// ESP32 -> POS:
//   HELLO VIETPOS-RATING 1  (khi khởi động)
//   RATE <mã đơn> <1|2|3>   (1 = không hài lòng, 2 = bình thường, 3 = hài lòng; gửi lại tới khi có ACK)
//   EXPIRED <mã đơn>        (hết giờ chờ mà khách không bấm)
//   ERR <lý do>

const char* PROTO = "VIETPOS-RATING 1";
const int BUTTONS[3] = {32, 25, 27};   // nút 1, 2, 3 nối xuống GND
// Mỗi đèn một việc.
const int LED_LINK = 18;    // xanh dương: sáng = đã kết nối POS, nháy = chưa kết nối
const int LED_INVITE = 21;  // vàng: nháy trong lúc chờ khách bấm
const int LED_OK = 22;      // xanh lá: sáng 3 giây khi POS đã nhận đánh giá
const int BOARD_LED = 2;    // đèn trên board, giống đèn kết nối

const unsigned long DEBOUNCE_MS = 30;
const unsigned long LINK_BLINK_MS = 500;      // nháy đèn kết nối khi chưa nối được POS
const unsigned long INVITE_BLINK_MS = 300;    // nháy đèn mời đánh giá
const unsigned long OK_ON_MS = 3000;
const unsigned long STARTUP_BLINK_MS = 250;        // nháy kiểm tra đèn khi cắm điện
const unsigned long STARTUP_BLINK_TOTAL_MS = 3000;          // đèn bấm thành công
const unsigned long RESEND_MS = 1500;         // gửi lại RATE nếu POS chưa ACK
const int RESEND_MAX = 20;
const unsigned long LINK_TIMEOUT_MS = 15000;  // không nhận PING quá lâu = coi như mất POS
const unsigned long MAX_ARM_SEC = 600;
const int MAX_KEY_LEN = 64;

bool stableState[3], lastRead[3];
unsigned long changedAt[3];

bool armed = false;
String armedKey;
unsigned long armedUntil = 0;

bool ratePending = false;
String rateKey;
int rateValue = 0;
unsigned long rateSentAt = 0;
int rateSends = 0;

bool okOn = false;
unsigned long okStart = 0;

unsigned long lastHostAt = 0;
unsigned long startupUntil = 0;
String lineBuf;

void disarm() {
  armed = false;
  armedKey = "";
}

bool validKey(const String& k) {
  if (k.length() < 8 || k.length() > MAX_KEY_LEN) return false;
  for (unsigned int i = 0; i < k.length(); i++) {
    char c = k[i];
    if (!(isalnum(c) || c == '-' || c == '_')) return false;
  }
  return true;
}

void sendRate() {
  Serial.print("RATE "); Serial.print(rateKey); Serial.print(' '); Serial.println(rateValue);
  rateSentAt = millis();
  rateSends++;
}

void handleLine(String line) {
  line.trim();
  if (line.length() == 0) return;
  lastHostAt = millis();
  if (line == "PING") { Serial.print("PONG "); Serial.println(PROTO); return; }
  if (line == "DISARM") { disarm(); Serial.println("DISARMED"); return; }
  if (line.startsWith("ACK ")) {
    if (ratePending && line.substring(4) == rateKey) {
      ratePending = false;
      okOn = true;          // POS đã nhận → báo bấm thành công
      okStart = millis();
    }
    return;
  }
  if (line.startsWith("ARM ")) {
    String rest = line.substring(4);
    int sp = rest.indexOf(' ');
    String key = sp < 0 ? rest : rest.substring(0, sp);
    long sec = sp < 0 ? 60 : rest.substring(sp + 1).toInt();
    if (!validKey(key)) { Serial.println("ERR bad-key"); return; }
    if (sec <= 0) sec = 60;
    if (sec > (long)MAX_ARM_SEC) sec = MAX_ARM_SEC;
    armed = true;
    armedKey = key;
    armedUntil = millis() + (unsigned long)sec * 1000UL;
    okOn = false;
    Serial.print("ARMED "); Serial.println(key);
    return;
  }
  Serial.println("ERR unknown-command");
}

void readSerial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (lineBuf.length()) handleLine(lineBuf);
      lineBuf = "";
    } else if (lineBuf.length() < 128) {
      lineBuf += c;
    }
  }
}

void onPress(int idx) {
  if (!armed) return;  // chỉ nhận khi POS đang chờ đánh giá
  rateKey = armedKey;
  rateValue = idx + 1;
  ratePending = true;
  rateSends = 0;
  sendRate();
  armed = false;      // mỗi đơn chỉ nhận 1 lần bấm
  armedKey = "";
}

void setup() {
  Serial.begin(115200);
  pinMode(BOARD_LED, OUTPUT);
  const int leds[3] = {LED_LINK, LED_INVITE, LED_OK};
  for (int i = 0; i < 3; i++) {
    pinMode(BUTTONS[i], INPUT_PULLUP);
    pinMode(leds[i], OUTPUT);
    stableState[i] = lastRead[i] = digitalRead(BUTTONS[i]);
    changedAt[i] = 0;
  }
  // Báo HELLO ngay để POS nhận ra thiết bị (POS chỉ chờ HELLO khoảng 3 giây sau khi khởi động lại board).
  Serial.print("HELLO "); Serial.println(PROTO);
  // Kiểm tra đèn khi cắm điện: cả 3 đèn nháy cùng lúc trong 3 giây rồi tắt (chạy trong loop, không chặn).
  startupUntil = millis() + STARTUP_BLINK_TOTAL_MS;
}

void loop() {
  unsigned long now = millis();
  readSerial();

  for (int i = 0; i < 3; i++) {
    bool r = digitalRead(BUTTONS[i]);
    if (r != lastRead[i]) { lastRead[i] = r; changedAt[i] = now; }
    if (r != stableState[i] && now - changedAt[i] >= DEBOUNCE_MS) {
      stableState[i] = r;
      if (r == LOW) onPress(i);
    }
  }

  if (armed && (long)(now - armedUntil) >= 0) {
    Serial.print("EXPIRED "); Serial.println(armedKey);
    disarm();
  }

  // So sánh có dấu: rateSentAt/okStart có thể được gán bằng millis() sau khi đã lấy `now` (trong readSerial/onPress).
  if (ratePending && (long)(now - rateSentAt) >= (long)RESEND_MS) {
    if (rateSends >= RESEND_MAX) ratePending = false;
    else sendRate();
  }

  // Vừa cắm điện: cả 3 đèn nháy cùng lúc, nút và lệnh POS vẫn được xử lý bình thường.
  if ((long)(now - startupUntil) < 0) {
    bool on = (now / STARTUP_BLINK_MS) % 2 == 0;
    digitalWrite(LED_LINK, on ? HIGH : LOW);
    digitalWrite(LED_INVITE, on ? HIGH : LOW);
    digitalWrite(LED_OK, on ? HIGH : LOW);
    digitalWrite(BOARD_LED, on ? HIGH : LOW);
    return;
  }

  // Đèn xanh lá: sáng 3 giây sau khi POS xác nhận đã nhận đánh giá.
  if (okOn && (long)(now - okStart) >= (long)OK_ON_MS) okOn = false;
  digitalWrite(LED_OK, okOn ? HIGH : LOW);

  // Đèn vàng: nháy trong lúc chờ khách bấm.
  digitalWrite(LED_INVITE, (armed && (now / INVITE_BLINK_MS) % 2 == 0) ? HIGH : LOW);

  // Đèn xanh dương (và D2 trên board): sáng = đã kết nối POS, nháy = chưa kết nối.
  bool linked = lastHostAt != 0 && now - lastHostAt < LINK_TIMEOUT_MS;
  bool linkOn = linked || (now / LINK_BLINK_MS) % 2 == 0;
  digitalWrite(LED_LINK, linkOn ? HIGH : LOW);
  digitalWrite(BOARD_LED, linkOn ? HIGH : LOW);
}
