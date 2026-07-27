#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ==========================================
// 1. KONFIGURASI PIN (WIRING SETUP)
// ==========================================
// PENTING: Mudah diubah! Hindari pin 34-39 untuk output.

// --- STIMULUS OUTPUT ---
const int LED_PIN    = 32;  // Mode Cahaya: Hubungkan ke [+] LED, [-] LED ke GND
const int BUZZER_PIN = 33;  // Mode Suara: Hubungkan ke [I/O] Buzzer 3-Pin, [VCC] ke 3.3V/5V, [GND] ke GND

// --- TOMBOL INPUT --- (Tombol terhubung antara Pin dan GND)
const int START_BTN  = 25;  // Tombol [START] / [KONFIRMASI]
const int STOP_BTN   = 27;  // Tombol [STOP]  / [REAKSI]
const int RESET_BTN  = 26;  // Tombol [RESET] / [KEMBALI KE AWAL]
const int MODE_BTN   = 14;  // Tombol [MODE]  / [PILIH STIMULUS]


// ==========================================
// 2. KONFIGURASI PROGRAM & LCD
// ==========================================
LiquidCrystal_I2C lcd(0x27, 16, 2);

const int MAX_TRIALS = 8;        // Total trial yang dijalankan
const int VALID_START_TRIAL = 3; // Trial ke-3 mulai dihitung (1 & 2 pengenalan)
const int DEBOUNCE_DELAY = 200;  // ms debounce untuk tombol

// Status Program (State Machine)
enum ProgramState {
  STATE_INITIAL_SCREEN = 0,
  STATE_MODE_SELECTION = 1,
  STATE_READY_SCREEN = 2,
  STATE_FINAL_RESULT = 3
};

// Mode Stimulus
enum Mode {
  MODE_LIGHT = 0,
  MODE_SOUND = 1,
  MODE_RANDOM = 2
};

const String MODE_NAMES[] = {"Light", "Sound", "Random"};

// ==========================================
// 3. VARIABEL GLOBAL
// ==========================================
ProgramState currentState = STATE_INITIAL_SCREEN;
int selectedMode = MODE_LIGHT;
int currentMode = MODE_LIGHT; 

unsigned long startTime = 0;
unsigned long elapsed = 0;
bool isRunning = false;

unsigned long results[MAX_TRIALS];
int trialCount = 0;
bool hasError = false;

bool finalResultShown = false;
String finalText = "";
int scrollIndex = 0;
unsigned long lastScroll = 0;
bool plxInitialized = false;

// ==========================================
// 4. FUNGSI UTILITAS & HARDWARE
// ==========================================

// Fungsi Debounce Tombol (Non-blocking)
bool isButtonPressed(int pin) {
  static unsigned long lastPress[40] = {0}; 
  unsigned long now = millis();
  if (pin < 40 && digitalRead(pin) == LOW && (now - lastPress[pin]) > DEBOUNCE_DELAY) { 
    lastPress[pin] = now;
    return true;
  }
  return false;
}

// Kontrol Stimulus
void startStimulus(int stimulusType) {
  if (stimulusType == MODE_LIGHT) {
    digitalWrite(LED_PIN, HIGH);
  } else if (stimulusType == MODE_SOUND) {
    digitalWrite(BUZZER_PIN, HIGH); 
  }
}

void stopAllStimulus() {
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
}

// Justifikasi teks ke tengah LCD
void lcdPrintCenter(int row, String text) {
  int pad = (16 - text.length()) / 2;
  if (pad < 0) pad = 0;
  lcd.setCursor(pad, row);
  lcd.print(text);
}

// ==========================================
// 5. FUNGSI KOMUNIKASI SERIAL (PLX-DAQ / GO)
// ==========================================
void initPLXDAQ() {
  if (!plxInitialized) {
    delay(2000); 
    Serial.println("CLEARDATA");
    delay(100);
    Serial.println("LABEL,Nama,PT,NIK,Timestamp,Mode,Trial,Reaction_ms,Status,Kategori");
    delay(100);
    Serial.println("DATA,TIME,System,0,0,READY");
    delay(100);
    plxInitialized = true;
  }
}

void sendDataToSerial(String mode, int trial, unsigned long reactionTime, String status, String kategori) {
  // Format: DATA, (kosong), (kosong), (kosong), TIME, Mode, Trial, Reaction_ms, Status, Kategori
  Serial.print("DATA,,,");
  Serial.print(",");
  Serial.print("TIME");
  Serial.print(",");
  Serial.print(mode);
  Serial.print(",");
  Serial.print(trial);
  Serial.print(",");
  Serial.print(reactionTime);
  Serial.print(",");
  Serial.print(status);
  Serial.print(",");
  Serial.println(kategori);
  
  Serial.flush();
  delay(50);
}

void sendFinalResultToSerial(String mode, float avgTime, String classification) {
  // Format: DATA, (kosong), (kosong), (kosong), TIME, Mode, FINAL, Avg_ms, Classification
  Serial.print("DATA,,,");
  Serial.print(",");
  Serial.print("TIME");
  Serial.print(",");
  Serial.print(mode);
  Serial.print(",");
  Serial.print("FINAL");
  Serial.print(",");
  Serial.print(avgTime, 1);
  Serial.print(",");
  Serial.println(classification);
  
  Serial.flush();
  delay(50);
}

void sendReadyToSerial() {
  Serial.println("DATA,,,,,READY,,,,,,");
  Serial.flush();
  delay(50);
}

// ==========================================
// 6. FUNGSI UI TAMPILAN LCD
// ==========================================
void displayInitialScreen() {
  lcd.clear();
  lcdPrintCenter(0, "REACTION TEST"); 
  lcdPrintCenter(1, "[PRESS START]");
  currentState = STATE_INITIAL_SCREEN;
}

void displayModeSelection() {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Select Mode:");
  lcd.setCursor(0, 1);
  lcd.print("> " + MODE_NAMES[selectedMode]);
  currentState = STATE_MODE_SELECTION;
}

void resetToReady() {
  stopAllStimulus();
  isRunning = false;
  finalResultShown = false; 
  lcd.clear();
  
  String modeHeader = "--" + MODE_NAMES[currentMode] + " MODE--";
  modeHeader.toUpperCase(); 
  
  lcdPrintCenter(0, modeHeader);
  lcdPrintCenter(1, "[PRESS START]");
  currentState = STATE_READY_SCREEN;
}

// ==========================================
// 7. LOGIKA ALUR TRIAL
// ==========================================
void resetCurrentTrialSet() {
  stopAllStimulus();
  isRunning = false; 
  trialCount = 0;
  hasError = false;
  finalResultShown = false;
  scrollIndex = 0;
  for (int i = 0; i < MAX_TRIALS; i++) results[i] = 0;
}

void resetAllTrials() {
  resetCurrentTrialSet();
  currentMode = MODE_LIGHT; 
  selectedMode = MODE_LIGHT;
  displayInitialScreen();
}

void showFinalResult() {
  unsigned long sum = 0;
  int validTrials = 0;

  for (int i = VALID_START_TRIAL - 1; i < MAX_TRIALS; i++) {
    if (results[i] > 0) {
      sum += results[i];
      validTrials++;
    }
  }

  float avg = (validTrials > 0) ? (float)sum / validTrials : 0;

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Avg: ");
  lcd.print(avg, 1);
  lcd.print(" ms");

  if (avg >= 150 && avg <= 239) finalText = "Normal";
  else if (avg >= 240 && avg <= 400) finalText = "Low level fatigue";
  else if (avg >= 401 && avg <= 579) finalText = "Moderate fatigue";
  else if (avg >= 580) finalText = "High fatigue"; 
  else finalText = "Invalid Result";

  sendFinalResultToSerial(MODE_NAMES[currentMode], avg, finalText);
  sendReadyToSerial();

  finalResultShown = true;
  scrollIndex = 0;
  lastScroll = millis();
  currentState = STATE_FINAL_RESULT;
}

void showError() {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Test Invalid!");
  lcd.setCursor(0,1);
  lcd.print("Error Detected");
  finalResultShown = false; 
  currentState = STATE_FINAL_RESULT;
}

void displayTrialResult(unsigned long time, int modeUsed) {
  stopAllStimulus();
  isRunning = false;
  elapsed = time;

  String kategori = (trialCount + 1 < VALID_START_TRIAL) ? "pengenalan" : "DATA_Inti";
  String currentModeName = MODE_NAMES[modeUsed];

  // LOGIKA: Jika error >1s (1000ms), ulangi trial
  if (elapsed > 1000) {
    lcd.clear();
    lcdPrintCenter(0, "Error! >1s");
    lcdPrintCenter(1, "ulangi trial");
    
    sendDataToSerial(currentModeName, trialCount + 1, elapsed, "ERROR", kategori);
    delay(2000); 
    resetToReady();
    return;
  } 
  
  // Jika sukses
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Reaction Time:");
  lcd.setCursor(0,1);
  lcd.print(elapsed);
  lcd.print(" ms");
  
  results[trialCount] = elapsed;
  sendDataToSerial(currentModeName, trialCount + 1, elapsed, "OK", kategori);
  
  trialCount++; 
  delay(1500); 

  if (trialCount >= MAX_TRIALS) {
    if (hasError) showError();
    else showFinalResult();
  } else {
    resetToReady(); 
  }
}

// Scrolling text hasil akhir
void handleResultScroll() {
  String padding = "   "; 
  String displayText = padding + finalText + padding;

  while (displayText.length() < 32) displayText += " ";

  if (millis() - lastScroll >= 300) {
    lcd.setCursor(0,1);
    if (scrollIndex + 16 <= displayText.length()) {
      lcd.print(displayText.substring(scrollIndex, scrollIndex + 16));
    } else {
      String part1 = displayText.substring(scrollIndex);
      String part2 = displayText.substring(0, 16 - part1.length());
      lcd.print(part1 + part2);
    }
    scrollIndex++;
    if (scrollIndex >= displayText.length()) scrollIndex = 0;
    lastScroll = millis();
  }
}

// ==========================================
// 8. SETUP & MAIN LOOP
// ==========================================
void setup() {
  Serial.begin(115200);
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT); 
  pinMode(START_BTN, INPUT_PULLUP); 
  pinMode(STOP_BTN, INPUT_PULLUP);
  pinMode(RESET_BTN, INPUT_PULLUP);
  pinMode(MODE_BTN, INPUT_PULLUP); 

  stopAllStimulus();
  
  lcd.init();
  lcd.backlight();
  
  initPLXDAQ();
  displayInitialScreen();
}

void loop() {
  // Tombol Reset selalu bisa dipanggil kapan saja
  if (isButtonPressed(RESET_BTN)) {
    resetAllTrials();
    return;
  }

  // State Machine
  switch (currentState) {
    
    case STATE_INITIAL_SCREEN:
      if (isButtonPressed(START_BTN)) {
        selectedMode = MODE_LIGHT;
        displayModeSelection();
      }
      break;

    case STATE_MODE_SELECTION:
      if (isButtonPressed(MODE_BTN)) {
        selectedMode = (selectedMode + 1) % 3;
        displayModeSelection(); 
      }
      if (isButtonPressed(START_BTN)) {
        currentMode = selectedMode;
        resetCurrentTrialSet(); 
        resetToReady();
      }
      break;

    case STATE_READY_SCREEN:
      if (!isRunning) {
        if (isButtonPressed(START_BTN) && trialCount < MAX_TRIALS) {
          // Cek jika tombol STOP sedang ditahan dari awal
          if (digitalRead(STOP_BTN) == LOW) {
            lcd.clear();
            lcdPrintCenter(0, "JANGAN TAHAN");
            lcdPrintCenter(1, "TOMBOL STOP!");
            delay(1500);
            resetToReady();
            break;
          }

          int stimulusToUse = (currentMode == MODE_RANDOM) ? random(2) : currentMode;
          startStimulus(stimulusToUse);
          
          startTime = millis();
          isRunning = true;

          lcd.clear();
          
          if (trialCount < (VALID_START_TRIAL - 1)) {
            lcdPrintCenter(0, "TRIAL " + String(trialCount + 1) + " (TEST)");
          } else {
            lcdPrintCenter(0, "TRIAL " + String(trialCount + 1));
          }
          
          lcd.setCursor(0,1);
          lcd.print("Time: ");
        }
      } else {
        elapsed = millis() - startTime;
        lcd.setCursor(6,1);
        lcd.print(elapsed);
        lcd.print(" ms ");

        if (isButtonPressed(STOP_BTN)) {
          int modeUsed = (digitalRead(LED_PIN) == HIGH) ? MODE_LIGHT : MODE_SOUND; 
          stopAllStimulus(); 
          displayTrialResult(elapsed, modeUsed);
        }
      }
      break;

    case STATE_FINAL_RESULT:
      if (finalResultShown) {
        handleResultScroll(); 
      }
      break;
  }
}
