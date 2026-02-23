/*
 * ARCADE BASKETBALL - P10 HUB12 (FIXED VERSION)
 * Tampilan: Timer (Kiri) | Skor (Kanan)
 *
 * WIRING:
 * P10 OE  -> D9
 * P10 A   -> D6
 * P10 B   -> D7
 * P10 CLK -> D13
 * P10 LAT -> D8
 * P10 DAT -> D11
 * GND     -> GND
 *
 * Sensor  -> D2 (E18-D80NK)
 * Tombol  -> D3 (Push Button ke GND)
 */

#include <SPI.h>
#include <DMD.h>
#include <TimerOne.h>
#include "SystemFont5x7.h"

// --- KONFIGURASI ---
#define DISPLAYS_ACROSS 1
#define DISPLAYS_DOWN 1
#define SENSOR_PIN 3
#define BUTTON_PIN 2
#define GAME_DURATION 45  // Waktu permainan (detik)

DMD dmd(DISPLAYS_ACROSS, DISPLAYS_DOWN);

// Variabel Global
int score = 0;
int timer = GAME_DURATION;
bool gameActive = false;
unsigned long lastTimerUpdate = 0;

// Variabel Sensor & Tombol
bool lastSensorState = HIGH;
bool lastButtonState = HIGH;

// Interrupt untuk refresh panel P10
void ScanDMD() { 
  dmd.scanDisplayBySPI();
}

// --- FUNGSI TAMPILAN (Ditaruh di atas biar dikenali) ---

void updateDisplay() {
  dmd.clearScreen(true);
  dmd.selectFont(SystemFont5x7);

  // 1. Tampilkan Timer (Kiri)
  char timerStr[5];
  sprintf(timerStr, "%02d", timer); // Format 2 digit
  dmd.drawString(1, 4, timerStr, 2, GRAPHICS_NORMAL);

  // 2. Garis Pemisah (Tengah)
  dmd.drawLine(15, 0, 15, 15, GRAPHICS_NORMAL);

  // 3. Tampilkan Skor (Kanan)
  char scoreStr[5];
  sprintf(scoreStr, "%02d", score); // Format 2 digit
  // Posisi X diatur supaya pas di kanan
  int xPosScore = (score > 99) ? 17 : 19; 
  dmd.drawString(xPosScore, 4, scoreStr, strlen(scoreStr), GRAPHICS_NORMAL);
}

void tampilkanStandby() {
  dmd.clearScreen(true);
  dmd.selectFont(SystemFont5x7);
  // Tulis "PUSH BTN"
  dmd.drawString(4, 1, "PUSH", 4, GRAPHICS_NORMAL);
  dmd.drawString(8, 9, "BTN", 3, GRAPHICS_NORMAL);
}

void gameOver() {
  gameActive = false;
  dmd.clearScreen(true);
  
  // --- TAHAP 1: Tampilkan "END" ---
  dmd.selectFont(SystemFont5x7);
  // Posisi X=7, Y=4 agar di tengah layar
  dmd.drawString(7, 4, "END", 3, GRAPHICS_NORMAL);
  
  delay(2000); // Tahan tulisan END selama 2 detik
  
  // --- TAHAP 2: Tampilkan "SCORE" & Angkanya ---
  dmd.clearScreen(true);
  
  // Baris Atas (Y=0): Tulisan "SCORE"
  // "SCORE" ada 5 huruf. Lebar pas di layar 32 pixel.
  dmd.drawString(1, 0, "SCORE", 5, GRAPHICS_NORMAL);
  
  // Baris Bawah (Y=8): Angka Skor
  char scoreStr[5];
  sprintf(scoreStr, "%d", score);
  
  // Rumus menengahkan angka (Auto Center)
  int textWidth = strlen(scoreStr) * 6; // Asumsi lebar per huruf 6px
  int xPos = (32 - textWidth) / 2;      // Rumus tengah: (Layar - Teks) / 2
  
  dmd.drawString(xPos, 9, scoreStr, strlen(scoreStr), GRAPHICS_NORMAL);
  
  delay(10000); // Tahan tampilan SCORE selama 3 detik sebelum reset
  
  // --- TAHAP 3: Kembali ke Menu Awal ---
  tampilkanStandby();
}


void resetGame() {
  score = 0;
  timer = GAME_DURATION;
  gameActive = true;
  lastTimerUpdate = millis();
  
  dmd.clearScreen(true);
  // Animasi "GO"
  dmd.selectFont(SystemFont5x7);
  dmd.drawString(10, 4, "GO!", 3, GRAPHICS_NORMAL);
  delay(1000);
  
  updateDisplay();
}

// --- SETUP & LOOP ---

void setup() {
  // Setup Timer Interrupt
  Timer1.initialize(5000);
  Timer1.attachInterrupt(ScanDMD);
  dmd.clearScreen(true);
  
  // Setup Pin
  pinMode(SENSOR_PIN, INPUT_PULLUP);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Tampilan Awal
  tampilkanStandby();
}

void loop() {
  // 1. BACA TOMBOL (START / RESET)
  bool currentButtonState = digitalRead(BUTTON_PIN);
  if (lastButtonState == HIGH && currentButtonState == LOW) {
    resetGame(); // Mulai game baru
    delay(200);  // Debounce tombol
  }
  lastButtonState = currentButtonState;

  // 2. LOGIKA GAME
  if (gameActive) {
    
    // Hitung Mundur Waktu
    if (millis() - lastTimerUpdate >= 1000) {
      timer--;
      lastTimerUpdate = millis();
      updateDisplay();
      
      // Cek Waktu Habis
      if (timer < 0) { 
        timer = 0;
        gameOver();
      }
    }

    // Baca Sensor (Skor)
    bool currentSensorState = digitalRead(SENSOR_PIN);
    
    // Deteksi bola (Falling Edge: HIGH -> LOW)
    if (lastSensorState == HIGH && currentSensorState == LOW) {
      score++;
      updateDisplay();
      delay(200); // Jeda agar 1 bola tidak terhitung 2x
    }
    lastSensorState = currentSensorState;
  }
}