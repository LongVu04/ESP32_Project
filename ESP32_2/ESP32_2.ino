#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ESP32Servo.h>

// --- CẤU HÌNH CHÂN THEO BẢNG ---
const int FLAME_PIN  = 26; // flame sensor -> D26
const int DHT_PIN    = 13; // dht11 -> d13
const int RELAY_PIN  = 25; // RELAY 2 CHÂN 5V (CÒI-IN1) -> d25
const int SERVO_PIN  = 17; // sg90 -> d17
const int LM393_PIN  = 16; // lm393 -> d16
const int SDA_PIN    = 22; // sda -> d22
const int SCL_PIN    = 23; // scl -> d23

// --- CẤU HÌNH MỨC TÍN HIỆU (ĐỔI NẾU MẠCH CỦA BẠN NGƯỢC LOGIC) ---
const bool FLAME_ACTIVE_LOW = true;  // Nhiều cảm biến lửa xuất LOW khi có lửa
const bool LM393_ACTIVE_LOW = true;  // Nhiều module LM393 xuất LOW khi có tín hiệu
const bool RELAY_ACTIVE_LOW = true;  // Đổi thành false nếu relay kích mức HIGH

// --- CẤU HÌNH GÓC SERVO & THỜI GIAN ---
const int SERVO_gocCu = 0;
const int SERVO_goc90 = 90;
const unsigned long THOI_GIAN_QUAY_LAI = 5000; // 5 giây sau khi hết tín hiệu người

// --- KHỞI TẠO ĐỐI TƯỢNG ---
#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2); // Nếu không lên chữ thử đổi 0x27 thành 0x3F
Servo sg90;

// --- BIẾN TRẠNG THÁI ---
bool daQuay90 = false;
bool dangChoQuayLai = false;
unsigned long thoiDiemMatNguoi = 0;
unsigned long lanDocDhtCuoi = 0;
float nhietDoHienTai = NAN;
String dong1Truoc = "";
String dong2Truoc = "";

void setCoi(bool bat) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, bat ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, bat ? HIGH : LOW);
  }
}

bool coLua() {
  int val = digitalRead(FLAME_PIN);
  return FLAME_ACTIVE_LOW ? (val == LOW) : (val == HIGH);
}

bool coNguoi() {
  int val = digitalRead(LM393_PIN);
  return LM393_ACTIVE_LOW ? (val == LOW) : (val == HIGH);
}

void hienThiLcd(String d1, String d2) {
  if (d1 == dong1Truoc && d2 == dong2Truoc) return;
  dong1Truoc = d1;
  dong2Truoc = d2;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(d1);
  lcd.setCursor(0, 1);
  lcd.print(d2);
}

void setup() {
  Serial.begin(115200);

  pinMode(FLAME_PIN, INPUT);
  pinMode(LM393_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  setCoi(false); // Tắt còi khi khởi động

  dht.begin();

  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init();
  lcd.backlight();

  sg90.setPeriodHertz(50);
  sg90.attach(SERVO_PIN, 500, 2400);
  sg90.write(SERVO_gocCu);

  // 1. Khi bắt đầu khởi động: LCD hiện "xin chao" trong 3s
  hienThiLcd("xin chao", "");
  delay(3000);

  // Đọc nhiệt độ lần đầu
  nhietDoHienTai = dht.readTemperature();
  lanDocDhtCuoi = millis();
}

void loop() {
  unsigned long now = millis();

  // Cập nhật nhiệt độ DHT11 mỗi 2 giây
  if (now - lanDocDhtCuoi >= 2000) {
    lanDocDhtCuoi = now;
    float t = dht.readTemperature();
    if (!isnan(t)) {
      nhietDoHienTai = t;
    }
  }

  // 4. Ưu tiên cao nhất: Khi phát hiện lửa -> LCD báo "chay de" và còi kêu đến khi hết lửa
  if (coLua()) {
    setCoi(true);
    hienThiLcd("chay de", "");
    return;
  } else {
    setCoi(false);
  }

  // 3. Khi phát hiện người -> LCD hiện "fuwa fuwa", servo quay 90 độ và đứng yên
  if (coNguoi()) {
    dangChoQuayLai = false;
    if (!daQuay90) {
      sg90.write(SERVO_goc90);
      daQuay90 = true;
    }
    hienThiLcd("fuwa fuwa", "");
  } else {
    // Không còn tín hiệu người -> sau 5s servo tự động quay lại vị trí cũ
    if (daQuay90 && !dangChoQuayLai) {
      dangChoQuayLai = true;
      thoiDiemMatNguoi = now;
    }

    if (dangChoQuayLai && (now - thoiDiemMatNguoi >= THOI_GIAN_QUAY_LAI)) {
      sg90.write(SERVO_gocCu);
      daQuay90 = false;
      dangChoQuayLai = false;
    }

    // 2. Sau khởi động (và không có lửa/người): DHT11 báo nhiệt độ liên tục trên LCD
    String line2 = "";
    if (isnan(nhietDoHienTai)) {
      line2 = "Loi doc DHT11";
    } else {
      line2 = "Nhiet do: " + String(nhietDoHienTai, 1) + " C";
    }
    hienThiLcd("DHT11", line2);
  }
}
