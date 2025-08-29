#include <WiFi.h>
#include <WebServer.h> 
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>

// Deklarasi objek OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Deklarasi objek servo
Servo servoX; // Servo untuk gerakan kanan-kiri (horizontal)
Servo servoY; // Servo untuk gerakan atas-bawah (vertikal)

// Konfigurasi WiFi
const char* ssid = "Absolute Solver";
const char* password = "CynIsTheCutestBotEver3";

// Inisialisasi Web Server
WebServer server(80);

// Pin yang digunakan untuk servo
int servoXPin = 13; // Pin untuk servo horizontal (kanan-kiri)
int servoYPin = 12; // Pin untuk servo vertikal (atas-bawah)

// Fungsi untuk membuat halaman web utama
String getHTMLPage() {
  String html = "<!DOCTYPE html>";
  html += "<html><head><title>Servo Control</title>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; max-width: 600px; margin: 0 auto; padding: 20px; }";
  html += ".control-section { margin-bottom: 20px; }";
  html += "h1 { color: #333; }";
  html += "input[type='range'] { width: 100%; }";
  html += "button { background-color: #4CAF50; border: none; color: white; padding: 10px 15px; ";
  html += "text-align: center; text-decoration: none; display: inline-block; font-size: 16px; ";
  html += "margin: 4px 2px; cursor: pointer; border-radius: 4px; }";
  html += "button:hover { background-color: #45a049; }";
  html += "</style>";
  html += "<script>";
  html += "function updateServo(axis, value) {";
  html += "  fetch('/control?servo' + axis + '=' + value);";
  html += "}";
  html += "function triggerNodding() {";
  html += "  console.log('Triggering nodding animation');";
  html += "  fetch('/nodding').then(response => {";
  html += "    console.log('Nodding response:', response);";
  html += "  }).catch(error => {";
  html += "    console.error('Error triggering nodding:', error);";
  html += "  });";
  html += "}";
  html += "</script>";
  html += "</head><body>";
  html += "<h1>Robot Head Servo Control</h1>";
  
  html += "<div class='control-section'>";
  html += "<h2>Horizontal Servo (X-Axis)</h2>";
  html += "<input type='range' min='30' max='150' value='90' ";
  html += "oninput='updateServo(\"X\", this.value)'>";
  html += "</div>";
  
  html += "<div class='control-section'>";
  html += "<h2>Vertical Servo (Y-Axis)</h2>";
  html += "<input type='range' min='50' max='130' value='90' ";
  html += "oninput='updateServo(\"Y\", this.value)'>";
  html += "</div>";
  
  html += "<div class='control-section'>";
  html += "<h2>Actions</h2>";
  html += "<button onclick='triggerNodding()'>Nodding</button>";
  html += "</div>";
  
  html += "</body></html>";
  
  return html;
}

// Variabel untuk sudut servo
int targetAngleX = 90;
int currentAngleX = 90;
int targetAngleY = 90;
int currentAngleY = 90;
float servoXSpeed = 0.1; // Kecepatan gerakan servo (derajat per milidetik)
float servoYSpeed = 0.1; // Kecepatan gerakan servo (derajat per milidetik)

// Batas sudut untuk servo Y (atas-bawah)
const int minAngleY = 75; // Batas bawah
const int maxAngleY = 105; // Batas atas

// Variabel untuk animasi berkedip
unsigned long previousBlinkMillis = 0;
const long blinkInterval = 10000; // Berkedip setiap 10 detik
bool isBlinking = false;

// Variabel untuk animasi menyipit
unsigned long previousSquintMillis = 0;
const long squintInterval = 5000; // Menyipit setiap 5 detik
bool isSquinting = false;

// Variabel untuk animasi bosan (cemberut)
unsigned long previousBoredMillis = 0;
unsigned long nextBoredInterval = 0;     // Interval acak antara 25-50 detik
const long boredDuration = 10000;        // Durasi muka cemberut (10 detik)
bool isBored = false;
unsigned long boredStartTime = 0;        // Waktu mulai animasi bosan

// Variabel untuk animasi melirik
unsigned long previousGlanceMillis = 0;
unsigned long nextGlanceInterval = 0;    // Interval acak antara 5-10 detik
const long glanceDuration = 1000;        // Durasi melirik (1 detik)
bool isGlancing = false;
unsigned long glanceStartTime = 0;       // Waktu mulai animasi melirik
int glanceDirection = 0;                 // 0: kiri, 1: kanan

// Variabel untuk gerakan servo acak (horizontal)
unsigned long previousServoXRandomMillis = 0;
unsigned long nextServoXRandomInterval = 0; // Interval acak antara 5-10 detik
const long servoXRandomDuration = 3000;     // Durasi gerakan acak servo (3 detik)
bool isRandomServoXMoving = false;
unsigned long servoXRandomStartTime = 0;
int randomServoXAngle = 90;

// Variabel untuk gerakan servo acak (vertikal)
unsigned long previousServoYRandomMillis = 0;
unsigned long nextServoYRandomInterval = 0; // Interval acak antara 7-15 detik
const long servoYRandomDuration = 2500;     // Durasi gerakan acak servo (2.5 detik)
bool isRandomServoYMoving = false;
unsigned long servoYRandomStartTime = 0;
int randomServoYAngle = 90;

// Variabel untuk gerakan nodding (mengangguk)
unsigned long previousNoddingMillis = 0;
unsigned long nextNoddingInterval = 0;    // Interval acak antara 20-40 detik
const long noddingDuration = 3000;        // Durasi anggukan (3 detik)
bool isNodding = false;
unsigned long noddingStartTime = 0;
int noddingStep = 0;
int noddingAngles[] = {90, 100, 80, 95, 85, 90}; // Sekuens anggukan

// Variabel untuk gerakan menggeleng
unsigned long previousShakingMillis = 0;
unsigned long nextShakingInterval = 0;     // Interval acak antara 30-60 detik
const long shakingDuration = 3500;         // Durasi menggeleng (3.5 detik)
bool isShaking = false;
unsigned long shakingStartTime = 0;
int shakingStep = 0;
int shakingAngles[] = {90, 75, 105, 75, 105, 90}; // Sekuens menggeleng

// Variabel untuk idle random
unsigned long previousIdleRandomMillis = 0;
const long idleCheckInterval = 15000;     // Interval pengecekan setiap 15 detik
unsigned long nextIdleRandomInterval = 0; // Interval acak untuk idle
float idleChance = 20.0;                  // Peluang awal 20%
unsigned long lastIdleTime = 0;

// Deklarasi prototipe fungsi
void drawEyes(bool isBlinking, bool isSquinting, bool isBored, bool isGlancing, int glanceDirection);
void updateEyeDisplay();
int randomBoredInterval();
int randomGlanceInterval();
int randomServoXInterval();
int randomServoYInterval();
int randomNoddingInterval();
int randomShakingInterval();
void moveServoX(int targetAngle, float duration);
void moveServoY(int targetAngle, float duration);
void updateServos();
void performNodding();
void performShaking();

// Fungsi setup tambahan untuk WiFi
void setupWiFi() {
  // Koneksi ke WiFi
  WiFi.begin(ssid, password);
  
  // Tunggu koneksi
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  // Tampilkan alamat IP
  Serial.println("");
  Serial.println("WiFi connected.");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());

  // Tampilkan IP di OLED
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0,0);
  display.println("WiFi Connected");
  display.println("IP Address:");
  display.println(WiFi.localIP());
  display.display();
}

// Handler untuk halaman utama
void handleRoot() {
  server.send(200, "text/html", getHTMLPage());
}

void handleControl() {
  // Ambil parameter dari URL
  String servoXValue = server.arg("servoX");
  String servoYValue = server.arg("servoY");
  String animation = server.arg("animation");

  // Convert string ke integer, default 90 jika tidak ada input
  int xAngle = servoXValue.length() > 0 ? servoXValue.toInt() : 90;
  int yAngle = servoYValue.length() > 0 ? servoYValue.toInt() : 90;

  // Batasi sudut dalam rentang yang aman
  xAngle = constrain(xAngle, 30, 150);  // Batasan servo X
  yAngle = constrain(yAngle, 50, 130);  // Batasan servo Y

  // Jalankan perintah sesuai animasi
  if (animation == "nod") {
    performNodding();
  } else if (animation == "shake") {
    performShaking();
  } else if (animation == "idle") {
    performIdleRandomPosition();
  } else {
    // Gerakan servo manual
    moveServoX(xAngle, 300);  // Bergerak dalam 300ms
    moveServoY(yAngle, 300);  // Bergerak dalam 300ms
  }

  // Kirim respons balik
  String response = "Servo Command Executed\n";
  response += "X Angle: " + String(xAngle) + "\n";
  response += "Y Angle: " + String(yAngle);
  server.send(200, "text/plain", response);
}

// Handler untuk 404
void handleNotFound() {
  server.send(404, "text/plain", "Not Found");
}

void setup() {
  // Inisialisasi Serial Monitor
  Serial.begin(115200);

  // Inisialisasi servo pada pin yang ditentukan
  servoX.attach(servoXPin);
  servoY.attach(servoYPin);
  servoX.write(90); // Set servo X ke posisi tengah saat startup
  servoY.write(90); // Set servo Y ke posisi tengah saat startup

  // Inisialisasi OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("OLED tidak terdeteksi!"));
    while (true); // Berhenti di sini jika OLED tidak terdeteksi
  }
  
  display.clearDisplay();
  
  // Setup WiFi
  setupWiFi();

  // Setup routes web server
  server.on("/", handleRoot);
  server.on("/control", handleControl);
  server.onNotFound(handleNotFound);

  // Mulai web server
  server.begin();
  Serial.println("HTTP server started");
 
  // Reset waktu awal
  previousBlinkMillis = millis();
  previousSquintMillis = millis();
  previousBoredMillis = millis();
  previousGlanceMillis = millis();
  previousServoXRandomMillis = millis();
  previousServoYRandomMillis = millis();
  previousNoddingMillis = millis();
  previousShakingMillis = millis();
  
  // Atur interval acak awal
  nextBoredInterval = randomBoredInterval();
  nextGlanceInterval = randomGlanceInterval();
  nextServoXRandomInterval = randomServoXInterval();
  nextServoYRandomInterval = randomServoYInterval();
  nextNoddingInterval = randomNoddingInterval();
  nextShakingInterval = randomShakingInterval();
  
  randomSeed(analogRead(0)); // Inisialisasi generator angka acak
  
  // Tampilkan mata normal langsung saat startup
  drawEyes(false, false, false, false, 0);
  
  // Lakukan sekuens servo startup
  // X-Axis (kanan-kiri)
  for (int i = 0; i < 2; i++) {
    servoX.write(75);
    delay(150);
    servoX.write(105);
    delay(150);
  }
  servoX.write(90); // Kembali ke posisi tengah
  
  // Y-Axis (atas-bawah)
  for (int i = 0; i < 2; i++) {
    servoY.write(80);
    delay(150);
    servoY.write(100);
    delay(150);
  }
  servoY.write(90); // Kembali ke posisi tengah
  
  Serial.println("Sistem aktif - Dual Servo Head Controller");

  // Inside setup() function, where you define other routes
  server.on("/", handleRoot);
  server.on("/control", handleControl);
  server.on("/nodding", handleNodding); // Add this line
  server.onNotFound(handleNotFound);
}

void loop() {

    // Cek koneksi WiFi
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi terputus. Mencoba reconnect...");
    WiFi.reconnect();
  }

  // Tangani klien web server
  server.handleClient();

  unsigned long currentMillis = millis();
  
  // Update posisi kedua servo
  updateServos();
  
  // Cek animasi untuk nodding (mengangguk)
  if (!isNodding && !isRandomServoYMoving && !isShaking) {
    if (currentMillis - previousNoddingMillis >= nextNoddingInterval) {
      isNodding = true;
      noddingStartTime = currentMillis;
      noddingStep = 0;
      Serial.println("Memulai animasi mengangguk");
    }
  } else if (isNodding) {
    performNodding();
    
    // Cek apakah animasi mengangguk sudah selesai
    if (currentMillis - noddingStartTime >= noddingDuration) {
      isNodding = false;
      previousNoddingMillis = currentMillis;
      nextNoddingInterval = randomNoddingInterval();
      moveServoY(90, 300); // Kembali ke posisi normal
      Serial.print("Selesai mengangguk. Interval mengangguk berikutnya: ");
      Serial.print(nextNoddingInterval / 1000);
      Serial.println(" detik");
    }
  }
  
  // Cek animasi untuk shaking (menggeleng)
  if (!isShaking && !isRandomServoXMoving && !isNodding) {
    if (currentMillis - previousShakingMillis >= nextShakingInterval) {
      isShaking = true;
      shakingStartTime = currentMillis;
      shakingStep = 0;
      Serial.println("Memulai animasi menggeleng");
    }
  } else if (isShaking) {
    performShaking();
    
    // Cek apakah animasi menggeleng sudah selesai
    if (currentMillis - shakingStartTime >= shakingDuration) {
      isShaking = false;
      previousShakingMillis = currentMillis;
      nextShakingInterval = randomShakingInterval();
      moveServoX(90, 300); // Kembali ke posisi normal
      Serial.print("Selesai menggeleng. Interval menggeleng berikutnya: ");
      Serial.print(nextShakingInterval / 1000);
      Serial.println(" detik");
    }
  }
  
  // Cek animasi servo random X (kanan-kiri)
  if (!isRandomServoXMoving && !isShaking) {
    // Cek apakah waktunya untuk gerakan servo acak
    if (currentMillis - previousServoXRandomMillis >= nextServoXRandomInterval) {
      isRandomServoXMoving = true;
      servoXRandomStartTime = currentMillis;
      randomServoXAngle = random(75, 106); // Acak antara 75 dan 105 derajat
      moveServoX(randomServoXAngle, 300); // Bergerak ke target dalam 0.3 detik
      Serial.print("Memulai gerakan servo X acak ke ");
      Serial.print(randomServoXAngle);
      Serial.println(" derajat");
    }
  } else if (isRandomServoXMoving) {
    // Cek apakah durasi gerakan acak servo sudah habis
    if (currentMillis - servoXRandomStartTime >= servoXRandomDuration) {
      isRandomServoXMoving = false;
      previousServoXRandomMillis = currentMillis;
      nextServoXRandomInterval = randomServoXInterval();
      moveServoX(90, 300); // Kembali ke posisi normal dalam 0.3 detik
      Serial.print("Selesai gerakan servo X acak. Interval acak berikutnya: ");
      Serial.print(nextServoXRandomInterval / 1000);
      Serial.println(" detik");
    }
  }
  
  // Cek animasi servo random Y (atas-bawah)
  if (!isRandomServoYMoving && !isNodding) {
    // Cek apakah waktunya untuk gerakan servo acak
    if (currentMillis - previousServoYRandomMillis >= nextServoYRandomInterval) {
      isRandomServoYMoving = true;
      servoYRandomStartTime = currentMillis;
      randomServoYAngle = random(minAngleY, maxAngleY + 1); // Acak antara minAngleY dan maxAngleY
      moveServoY(randomServoYAngle, 300); // Bergerak ke target dalam 0.3 detik
      Serial.print("Memulai gerakan servo Y acak ke ");
      Serial.print(randomServoYAngle);
      Serial.println(" derajat");
    }
  } else if (isRandomServoYMoving) {
    // Cek apakah durasi gerakan acak servo sudah habis
    if (currentMillis - servoYRandomStartTime >= servoYRandomDuration) {
      isRandomServoYMoving = false;
      previousServoYRandomMillis = currentMillis;
      nextServoYRandomInterval = randomServoYInterval();
      moveServoY(90, 300); // Kembali ke posisi normal dalam 0.3 detik
      Serial.print("Selesai gerakan servo Y acak. Interval acak berikutnya: ");
      Serial.print(nextServoYRandomInterval / 1000);
      Serial.println(" detik");
    }
  }

  // Cek apakah sudah waktunya berkedip
  if (currentMillis - previousBlinkMillis >= blinkInterval) {
    previousBlinkMillis = currentMillis;
    isBlinking = true;
    Serial.println("Berkedip!");
  }

  // Cek apakah sudah waktunya menyipit
  if (currentMillis - previousSquintMillis >= squintInterval) {
    previousSquintMillis = currentMillis;
    isSquinting = true;
    Serial.println("Menyipit!");
  }

  // Mengecek animasi bosan
  if (!isBored) {
    // Cek apakah waktunya untuk mulai bosan
    if (currentMillis - previousBoredMillis >= nextBoredInterval) {
      isBored = true;
      boredStartTime = currentMillis;
      Serial.println("Mulai bosan! Akan berlangsung 10 detik");
    }
  } else {
    // Cek apakah waktu bosan sudah habis (10 detik)
    if (currentMillis - boredStartTime >= boredDuration) {
      isBored = false;
      previousBoredMillis = currentMillis;
      nextBoredInterval = randomBoredInterval();
      Serial.print("Selesai bosan. Interval bosan berikutnya: ");
      Serial.print(nextBoredInterval / 1000);
      Serial.println(" detik");
    }
  }

  // Mengecek animasi melirik
  if (!isGlancing && !isBored) { // Tidak melirik saat sedang bosan
    // Cek apakah waktunya untuk mulai melirik
    if (currentMillis - previousGlanceMillis >= nextGlanceInterval) {
      isGlancing = true;
      glanceStartTime = currentMillis;
      glanceDirection = random(2); // 0: kiri, 1: kanan
      Serial.print("Mulai melirik ke ");
      Serial.print(glanceDirection == 0 ? "kiri" : "kanan");
      Serial.println("! Akan berlangsung 1 detik");
    }
  } else if (isGlancing) {
    // Cek apakah waktu melirik sudah habis (1 detik)
    if (currentMillis - glanceStartTime >= glanceDuration) {
      isGlancing = false;
      previousGlanceMillis = currentMillis;
      nextGlanceInterval = randomGlanceInterval();
      Serial.print("Selesai melirik. Interval melirik berikutnya: ");
      Serial.print(nextGlanceInterval / 1000);
      Serial.println(" detik");
    }
  }
  
  // Update tampilan mata
  updateEyeDisplay();
  
  // Cek idle random
  if (currentMillis - previousIdleRandomMillis >= idleCheckInterval) {
    previousIdleRandomMillis = currentMillis;
    
    // Generate angka acak untuk menentukan kesempatan
    float randomValue = random(100) / 100.0;
    
    if (randomValue < (idleChance / 100.0)) {
      // Jika kesempatan terpenuhi, lakukan idle random
      performIdleRandomPosition();
      
      // Reset kesempatan ke 20%
      idleChance = 20.0;
    } else {
      // Naikkan kesempatan jika tidak terjadi idle
      idleChance = min(idleChance + 5.0, 95.0);
      
      Serial.print("Kesempatan idle naik menjadi: ");
      Serial.print(idleChance);
      Serial.println("%");
    }
  }
  
  // Tambahkan kode untuk kembali ke posisi normal setelah idle
  if (lastIdleTime > 0 && (millis() - lastIdleTime >= nextIdleRandomInterval)) {
    // Kembalikan ke posisi normal
    moveServoX(90, 300);
    moveServoY(90, 300);
    
    lastIdleTime = 0;
    Serial.println("Kembali ke posisi normal setelah idle");
  }
  
  // Kecil delay untuk stabilitas
  delay(15);
}

// Fungsi untuk melakukan gerakan mengangguk
void performNodding() {
  unsigned long currentMillis = millis();
  float elapsedFraction = (float)(currentMillis - noddingStartTime) / noddingDuration;
  
  // Hitung indeks langkah berdasarkan waktu yang telah berlalu
  int maxSteps = sizeof(noddingAngles) / sizeof(noddingAngles[0]);
  int currentStep = min((int)(elapsedFraction * maxSteps), maxSteps - 1);
  
  // Jika kita pindah ke langkah baru, pindahkan servo ke sudut baru
  if (currentStep > noddingStep) {
    noddingStep = currentStep;
    moveServoY(noddingAngles[currentStep], 200); // Bergerak ke sudut berikutnya dalam 0.2 detik
  }
}

// Fungsi untuk melakukan gerakan menggeleng
void performShaking() {
  unsigned long currentMillis = millis();
  float elapsedFraction = (float)(currentMillis - shakingStartTime) / shakingDuration;
  
  // Hitung indeks langkah berdasarkan waktu yang telah berlalu
  int maxSteps = sizeof(shakingAngles) / sizeof(shakingAngles[0]);
  int currentStep = min((int)(elapsedFraction * maxSteps), maxSteps - 1);
  
  // Jika kita pindah ke langkah baru, pindahkan servo ke sudut baru
  if (currentStep > shakingStep) {
    shakingStep = currentStep;
    moveServoX(shakingAngles[currentStep], 200); // Bergerak ke sudut berikutnya dalam 0.2 detik
  }
}

// Fungsi untuk menggerakkan servo X ke sudut tertentu dengan durasi tertentu
void moveServoX(int target, float duration) {
  targetAngleX = target;
  servoXSpeed = abs(targetAngleX - currentAngleX) / duration;
}

// Fungsi untuk menggerakkan servo Y ke sudut tertentu dengan durasi tertentu
void moveServoY(int target, float duration) {
  // Pastikan target dalam batas yang diizinkan
  target = constrain(target, minAngleY, maxAngleY);
  targetAngleY = target;
  servoYSpeed = abs(targetAngleY - currentAngleY) / duration;
}

// Fungsi untuk memperbarui posisi kedua servo
void updateServos() {
  // Update servo X (kanan-kiri)
  if (currentAngleX != targetAngleX) {
    // Hitung langkah yang diperlukan berdasarkan waktu yang telah berlalu
    float stepX = servoXSpeed * 15; // 15ms adalah delay perulangan
    
    // Tentukan arah pergerakan
    if (currentAngleX < targetAngleX) {
      currentAngleX += stepX;
      if (currentAngleX > targetAngleX) currentAngleX = targetAngleX;
    } else {
      currentAngleX -= stepX;
      if (currentAngleX < targetAngleX) currentAngleX = targetAngleX;
    }
    
    // Update posisi servo X
    servoX.write(round(currentAngleX));
  }
  
  // Update servo Y (atas-bawah)
  if (currentAngleY != targetAngleY) {
    // Hitung langkah yang diperlukan berdasarkan waktu yang telah berlalu
    float stepY = servoYSpeed * 15; // 15ms adalah delay perulangan
    
    // Tentukan arah pergerakan
    if (currentAngleY < targetAngleY) {
      currentAngleY += stepY;
      if (currentAngleY > targetAngleY) currentAngleY = targetAngleY;
    } else {
      currentAngleY -= stepY;
      if (currentAngleY < targetAngleY) currentAngleY = targetAngleY;
    }
    
    // Update posisi servo Y
    servoY.write(round(currentAngleY));
  }
}

void handleNodding() {
  Serial.println("Nodding command received!");
  
  // Start nodding animation
  isNodding = true;
  noddingStartTime = millis();
  noddingStep = 0;
  
  // Execute the immediate nodding sequence
  moveServoY(100, 300); // Down
  delay(300);
  moveServoY(80, 300);  // Up
  delay(300);
  moveServoY(95, 300);  // Slight down
  delay(300);
  moveServoY(85, 300);  // Slight up
  delay(300);
  moveServoY(90, 300);  // Back to center
  
  // Reset nodding state after manual sequence
  isNodding = false;
  previousNoddingMillis = millis();
  nextNoddingInterval = randomNoddingInterval();
  
  server.send(200, "text/plain", "Nodding animation executed");
}

// Fungsi untuk menghasilkan interval acak untuk idle
int randomIdleInterval() {
  return random(7000, 15001); // 7-15 detik
}

// Fungsi untuk melakukan idle random ke sudut ekstrem
void performIdleRandomPosition() {
  int targetX, targetY;
  
  // Pilih sudut acak untuk X (kiri/kanan)
  targetX = (random(2) == 0) ? 30 : 150;
  
  // Pilih sudut acak untuk Y (atas/bawah)
  targetY = (random(2) == 0) ? 50 : 130;
  
  // Gerakkan servo
  moveServoX(targetX, 300);
  moveServoY(targetY, 300);
  
  // Catat waktu mulai idle
  lastIdleTime = millis();
  
  // Interval idle
  nextIdleRandomInterval = randomIdleInterval();
  
  Serial.print("Idle random ke posisi X: ");
  Serial.print(targetX);
  Serial.print(", Y: ");
  Serial.println(targetY);
}

// Fungsi untuk menghasilkan interval acak antara 25-50 detik (dalam milidetik)
int randomBoredInterval() {
  return random(25000, 50001); // 25000 hingga 50000 milidetik
}

// Fungsi untuk menghasilkan interval acak antara 5-10 detik (dalam milidetik)
int randomGlanceInterval() {
  return random(5000, 10001); // 5000 hingga 10000 milidetik
}

// Fungsi untuk menghasilkan interval acak antara 5-10 detik (dalam milidetik) untuk servo X
int randomServoXInterval() {
  return random(5000, 10001); // 5000 hingga 10000 milidetik
}

// Fungsi untuk menghasilkan interval acak antara 7-15 detik (dalam milidetik) untuk servo Y
int randomServoYInterval() {
  return random(7000, 15001); // 7000 hingga 15000 milidetik
}

// Fungsi untuk menghasilkan interval acak antara 20-40 detik (dalam milidetik) untuk mengangguk
int randomNoddingInterval() {
  return random(20000, 40001); // 20000 hingga 40000 milidetik
}

// Fungsi untuk menghasilkan interval acak antara 30-60 detik (dalam milidetik) untuk menggeleng
int randomShakingInterval() {
  return random(30000, 60001); // 30000 hingga 60000 milidetik
}

// Fungsi untuk memperbarui tampilan mata dan mengelola animasi
void updateEyeDisplay() {
  unsigned long currentMillis = millis();
  
  // Prioritas: berkedip terlebih dahulu, lalu menyipit/bosan/melirik
  if (isBlinking) {
    drawEyes(true, false, isBored, isGlancing, glanceDirection);
    delay(200);                    // Durasi kedip 0,2 detik
    drawEyes(false, false, isBored, isGlancing, glanceDirection); // Kembali ke mata normal/bosan/melirik setelah berkedip
    isBlinking = false;            // Reset flag berkedip
    Serial.println("Selesai berkedip");
    
    // Reset waktu berkedip
    previousBlinkMillis = currentMillis;
  } 
  else if (isSquinting && !isBored) { // Hanya menyipit jika tidak sedang bosan
    drawEyes(false, true, false, isGlancing, glanceDirection);
    delay(200);                    // Durasi menyipit 0,2 detik
    drawEyes(false, false, false, isGlancing, glanceDirection); // Kembali ke mata normal/melirik setelah menyipit
    isSquinting = false;           // Reset flag menyipit
    Serial.println("Selesai menyipit");
    
    // Reset waktu menyipit
    previousSquintMillis = currentMillis;
  } 
  else {
    // Perbarui status berkedip
    if (currentMillis - previousBlinkMillis >= blinkInterval) {
      previousBlinkMillis = currentMillis;
      isBlinking = true;
      Serial.println("Berkedip (dalam loop)!");
    }
    
    // Perbarui status menyipit (jika tidak sedang bosan)
    if (!isBored && currentMillis - previousSquintMillis >= squintInterval) {
      previousSquintMillis = currentMillis;
      isSquinting = true;
      Serial.println("Menyipit (dalam loop)!");
    }
    
    // Cek status bosan
    if (!isBored) {
      if (currentMillis - previousBoredMillis >= nextBoredInterval) {
        isBored = true;
        boredStartTime = currentMillis;
        Serial.println("Mulai bosan dalam loop! Akan berlangsung 10 detik");
      }
    } else {
      if (currentMillis - boredStartTime >= boredDuration) {
        isBored = false;
        previousBoredMillis = currentMillis;
        nextBoredInterval = randomBoredInterval();
        Serial.print("Selesai bosan dalam loop. Interval bosan berikutnya: ");
        Serial.print(nextBoredInterval / 1000);
        Serial.println(" detik");
      }
    }
    
    // Cek status melirik (jika tidak sedang bosan)
    if (!isGlancing && !isBored) {
      if (currentMillis - previousGlanceMillis >= nextGlanceInterval) {
        isGlancing = true;
        glanceStartTime = currentMillis;
        glanceDirection = random(2); // 0: kiri, 1: kanan
        Serial.print("Mulai melirik ke ");
        Serial.print(glanceDirection == 0 ? "kiri" : "kanan");
        Serial.println(" dalam loop! Akan berlangsung 1 detik");
      }
    } else if (isGlancing) {
      if (currentMillis - glanceStartTime >= glanceDuration) {
        isGlancing = false;
        previousGlanceMillis = currentMillis;
        nextGlanceInterval = randomGlanceInterval();
        Serial.print("Selesai melirik dalam loop. Interval melirik berikutnya: ");
        Serial.print(nextGlanceInterval / 1000);
        Serial.println(" detik");
      }
    }
    
    // Tampilkan mata sesuai kondisi
    drawEyes(false, false, isBored, isGlancing, glanceDirection);
  }
}

// Fungsi untuk menggambar dua mata dengan animasi
void drawEyes(bool isBlinking, bool isSquinting, bool isBored, bool isGlancing, int glanceDirection) {
  display.clearDisplay();
  
  // Posisi untuk mata yang lebih dekat satu sama lain
  int leftEyeX = 50;   // Mata kiri lebih ke kanan
  int rightEyeX = 78;  // Mata kanan lebih ke kiri
  int eyeY = 32;       // Tetap di tengah display
  
  // Pergeseran untuk animasi melirik
  int glanceOffset = 0;
  if (isGlancing) {
    glanceOffset = (glanceDirection == 0) ? -5 : 5; // Geser 5 pixel ke kiri atau kanan
  }
  
  if (isBlinking) {
    // Gambar mata menyipit penuh (berkedip)
    display.fillRect(leftEyeX - 12, eyeY - 2, 24, 4, WHITE);  // Mata kiri berkedip penuh
    display.fillRect(rightEyeX - 12, eyeY - 2, 24, 4, WHITE); // Mata kanan berkedip penuh
  } else if (isSquinting) {
    // Gambar mata menyipit lebih kecil
    display.fillRect(leftEyeX - 12, eyeY, 24, 2, WHITE);  // Mata kiri menyipit tipis
    display.fillRect(rightEyeX - 12, eyeY, 24, 2, WHITE); // Mata kanan menyipit tipis
  } else if (isBored) {
    // Mata cemberut (bosan) - lingkaran lonjong dengan alis horizontal di bawah posisi normal
    
    // Mata kiri (bulat lonjong terisi)
    display.fillCircle(leftEyeX, eyeY - 4, 8, WHITE); 
    display.fillCircle(leftEyeX, eyeY + 4, 8, WHITE); 
    display.fillRect(leftEyeX - 8, eyeY - 4, 17, 9, WHITE); // Lebarkan untuk mengisi celah
    
    // Alis kiri - persegi panjang horizontal dan lebih rendah dari normal
    display.fillRect(leftEyeX - 10, eyeY - 12, 20, 3, WHITE); // Alis horizontal
    
    // Mata kanan (bulat lonjong terisi)
    display.fillCircle(rightEyeX, eyeY - 4, 8, WHITE); 
    display.fillCircle(rightEyeX, eyeY + 4, 8, WHITE); 
    display.fillRect(rightEyeX - 8, eyeY - 4, 17, 9, WHITE); // Lebarkan untuk mengisi celah
    
    // Alis kanan - persegi panjang horizontal dan lebih rendah dari normal
    display.fillRect(rightEyeX - 10, eyeY - 12, 20, 3, WHITE); // Alis horizontal
  } else {
    // Mata kiri (bulat lonjong terisi) - normal atau melirik
    display.fillCircle(leftEyeX + glanceOffset, eyeY - 4, 8, WHITE); 
    display.fillCircle(leftEyeX + glanceOffset, eyeY + 4, 8, WHITE); 
    display.fillRect(leftEyeX - 8 + glanceOffset, eyeY - 4, 17, 9, WHITE); // Lebarkan untuk mengisi celah

    // Mata kanan (bulat lonjong terisi) - normal atau melirik
    display.fillCircle(rightEyeX + glanceOffset, eyeY - 4, 8, WHITE); 
    display.fillCircle(rightEyeX + glanceOffset, eyeY + 4, 8, WHITE); 
    display.fillRect(rightEyeX - 8 + glanceOffset, eyeY - 4, 17, 9, WHITE); // Lebarkan untuk mengisi celah
  }

  display.display();
}