#include <WiFi.h>
#include <WebServer.h>
#include <Stepper.h>

// --- THÔNG TIN WIFI AP CỦA ESP32 ---
const char* ssid = "ESP32_CONG_THONG_MINH";
const char* password = "12345678"; // Mật khẩu wifi ít nhất 8 ký tự

WebServer server(80);

// --- CẤU HÌNH ĐỘNG CƠ 1 (LS901 - DC MOTOR) ---
const int LS901_A = 25;
const int LS901_B = 33;
const int LIMIT_SWITCH_1 = 26; // Hành trình 1
const int LIMIT_SWITCH_2 = 27; // Hành trình 2

// --- CẤU HÌNH ĐỘNG CƠ 2 (ĐỘNG CƠ BƯỚC 28BYJ-48) ---
const int stepsPerRevolution = 2048; 
Stepper myStepper(stepsPerRevolution, 5, 19, 18, 21);
const int limitSwitchD4 = 4;   
const int limitSwitchD16 = 16; 

// --- BIẾN TRẠNG THÁI ---
bool dcRunning = false;       
int dcDirection = 1;          

bool stepperRunning = false;  
bool stepperForward = true;   

// Giao diện Web HTML điều khiển
const char MAIN_page[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Dieu Khien Thiet Bi ESP32</title>
  <style>
    body { font-family: Arial, sans-serif; text-align: center; margin-top: 30px; background-color: #f4f4f9; }
    .card { background: white; padding: 20px; margin: 15px auto; width: 90%; max-width: 400px; border-radius: 10px; box-shadow: 0px 0px 10px rgba(0,0,0,0.1); }
    h2 { color: #333; }
    a.button { display: block; width: 80%; margin: 10px auto; padding: 12px; font-size: 16px; color: white; background-color: #007BFF; border: none; border-radius: 5px; text-decoration: none; cursor: pointer; }
    a.button:active { background-color: #0056b3; }
    a.stop { background-color: #dc3545; }
    a.stop:active { background-color: #a71d2a; }
  </style>
</head>
<body>
  <h2>ĐIỀU KHIỂN CỔNG & ĐỘNG CƠ</h2>
  
  <div class="card">
    <h3>Động cơ LS901 (DC)</h3>
    <a class="button" href="/dc_on_thuan">Quay Thuận (Mở)</a>
    <a class="button" href="/dc_on_nguoc">Quay Ngược (Đóng)</a>
    <a class="button stop" href="/dc_off">Dừng / Tắt</a>
  </div>

  <div class="card">
    <h3>Động cơ Bước (ULN2003)</h3>
    <a class="button" href="/step_mo">Mở (Hướng D16)</a>
    <a class="button" href="/step_dong">Đóng (Hướng D4)</a>
    <a class="button stop" href="/step_off">Dừng / Tắt</a>
  </div>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", MAIN_page);
}

// Điều khiển Động cơ DC
void handleDcOnThuan() {
  dcRunning = true;
  dcDirection = 1;
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleDcOnNguoc() {
  dcRunning = true;
  dcDirection = -1;
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleDcOff() {
  dcRunning = false;
  digitalWrite(LS901_A, LOW);
  digitalWrite(LS901_B, LOW);
  server.sendHeader("Location", "/");
  server.send(303);
}

// Điều khiển Động cơ Bước (Đã chuẩn hóa lại chiều cho D16 là Mở, D4 là Đóng)
void handleStepMo() {
  stepperRunning = true;
  stepperForward = true;  // Hướng quay về D16
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleStepDong() {
  stepperRunning = true;
  stepperForward = false; // Hướng quay về D4
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleStepOff() {
  stepperRunning = false;
  server.sendHeader("Location", "/");
  server.send(303);
}

void setup() {
  Serial.begin(115200);

  // Cấu hình chân Động cơ DC
  pinMode(LS901_A, OUTPUT);
  pinMode(LS901_B, OUTPUT);
  pinMode(LIMIT_SWITCH_1, INPUT_PULLUP);
  pinMode(LIMIT_SWITCH_2, INPUT_PULLUP);

  // Cấu hình chân Động cơ Bước
  myStepper.setSpeed(12);
  pinMode(limitSwitchD4, INPUT_PULLUP);
  pinMode(limitSwitchD16, INPUT_PULLUP);

  // Khởi tạo Access Point
  WiFi.softAP(ssid, password);
  Serial.println("Da phat Wifi AP thanh cong!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP()); // 192.168.4.1

  // Khai báo các đường dẫn Web Server
  server.on("/", handleRoot);
  server.on("/dc_on_thuan", handleDcOnThuan);
  server.on("/dc_on_nguoc", handleDcOnNguoc);
  server.on("/dc_off", handleDcOff);
  server.on("/step_mo", handleStepMo);
  server.on("/step_dong", handleStepDong);
  server.on("/step_off", handleStepOff);
  
  server.begin();
}

void loop() {
  server.handleClient(); 

  // --- 1. ĐIỀU KHIỂN ĐỘNG CƠ DC (LS901) ---
  if (dcRunning) {
    if (dcDirection == 1 && digitalRead(LIMIT_SWITCH_1) == LOW) {
      digitalWrite(LS901_A, LOW);
      digitalWrite(LS901_B, LOW);
      dcRunning = false; 
      Serial.println("Da cham hanh trinh 1, dung dong co DC!");
    } 
    else if (dcDirection == -1 && digitalRead(LIMIT_SWITCH_2) == LOW) {
      digitalWrite(LS901_A, LOW);
      digitalWrite(LS901_B, LOW);
      dcRunning = false; 
      Serial.println("Da cham hanh trinh 2, dung dong co DC!");
    } else {
      if (dcDirection == 1) {
        digitalWrite(LS901_A, HIGH);
        digitalWrite(LS901_B, LOW);
      } else {
        digitalWrite(LS901_A, LOW);
        digitalWrite(LS901_B, HIGH);
      }
    }
  } else {
    digitalWrite(LS901_A, LOW);
    digitalWrite(LS901_B, LOW);
  }

  // --- 2. ĐIỀU KHIỂN ĐỘNG CƠ BƯỚC (ULN2003) ---
  if (stepperRunning) {
    // Kiểm tra chạm công tắc D16 khi đang chạy hướng Mở
    if (stepperForward && digitalRead(limitSwitchD16) == LOW) {
      stepperRunning = false; 
      Serial.println("Da cham hanh trinh D16 (Mo), dung dong co buoc!");
    }
    // Kiểm tra chạm công tắc D4 khi đang chạy hướng Đóng
    else if (!stepperForward && digitalRead(limitSwitchD4) == LOW) {
      stepperRunning = false; 
      Serial.println("Da cham hanh trinh D4 (Dong), dung dong co buoc!");
    } else {
      if (stepperForward) {
        myStepper.step(5);  // Hướng về D16
      } else {
        myStepper.step(-5); // Hướng về D4
      }
    }
  }
}
