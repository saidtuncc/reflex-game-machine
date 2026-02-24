/**
 * ESP32 Reflex Game Machine
 *
 * Refleks oyun makinesi ana yazılımı.
 * - 8 adet servo motor ile çubukları kontrol eder
 * - Jeton sensörü ile oyunu başlatır
 * - Geri sayım ve rastgele çubuk düşürme sistemi
 *
 * Oyun Akışı:
 * 1. Jeton atılır -> COIN_INSERTED state
 * 2. Buton basılır -> COUNTDOWN state (5 saniye)
 * 3. Geri sayım biter -> PLAYING state
 * 4. Çubuklar rastgele düşer
 * 5. Tüm çubuklar düşer -> GAME_OVER state
 * 6. Reset -> IDLE state
 */

#include "config.h"
#include <Arduino.h>
#include <ESP32Servo.h>

// ============================================
// OYUN STATE DEFİNİSYONLARI
// ============================================
enum GameState {
  STATE_IDLE,          // Bekleme - jeton bekleniyor
  STATE_COIN_INSERTED, // Jeton atıldı - buton bekleniyor
  STATE_COUNTDOWN,     // Geri sayım (5-4-3-2-1)
  STATE_PLAYING,       // Oyun aktif - çubuklar düşüyor
  STATE_GAME_OVER,     // Oyun bitti
  STATE_RESETTING      // Servolar sıfırlanıyor
};

// ============================================
// GLOBAL DEĞİŞKENLER
// ============================================
Servo servos[SERVO_COUNT];              // Servo nesneleri
GameState currentState = STATE_IDLE;    // Mevcut oyun durumu
bool rodDropped[SERVO_COUNT];           // Her çubuk için düşme durumu
unsigned long rodDropTime[SERVO_COUNT]; // Her çubuk için düşme zamanı
int droppedCount = 0;                   // Düşen çubuk sayısı

// Buton ve sensör değişkenleri
volatile bool coinDetected = false;
unsigned long lastCoinTime = 0;
unsigned long lastButtonTime = 0;

// Zamanlama değişkenleri
unsigned long countdownStartTime = 0;
unsigned long gameOverTime = 0;
unsigned long lastLedBlink = 0;
int countdownValue = COUNTDOWN_SECONDS;

// ============================================
// INTERRUPT HANDLER - JETON SENSÖRÜ
// ============================================
void IRAM_ATTR onCoinInserted() {
  unsigned long currentTime = millis();
  if (currentTime - lastCoinTime > COIN_DEBOUNCE_MS) {
    coinDetected = true;
    lastCoinTime = currentTime;
  }
}

// ============================================
// FONKSİYONLAR
// ============================================

/**
 * Tüm servoları başlat ve tutma pozisyonuna getir
 */
void initServos() {
  Serial.println("[INIT] Servolar başlatılıyor...");

  // ESP32Servo için PWM frekansı ayarı
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  for (int i = 0; i < SERVO_COUNT; i++) {
    servos[i].setPeriodHertz(50);               // Standart 50Hz servo
    servos[i].attach(SERVO_PINS[i], 500, 2400); // min/max pulse width
    servos[i].write(SERVO_HOLD_ANGLE);
    Serial.printf("[INIT] Servo %d (GPIO %d) -> TUTMA pozisyonu\n", i + 1,
                  SERVO_PINS[i]);
    delay(100);
  }

  Serial.println("[INIT] Tüm servolar hazır!");
}

/**
 * Tüm çubukları sıfırla (tutma pozisyonuna getir)
 */
void resetAllRods() {
  Serial.println("[RESET] Çubuklar sıfırlanıyor...");

  for (int i = 0; i < SERVO_COUNT; i++) {
    servos[i].write(SERVO_HOLD_ANGLE);
    rodDropped[i] = false;
    rodDropTime[i] = 0;
    delay(RESET_DELAY_MS);
    Serial.printf("[RESET] Servo %d -> TUTMA pozisyonu\n", i + 1);
  }

  droppedCount = 0;
  Serial.println("[RESET] Tüm çubuklar hazır!");
}

/**
 * Belirtilen çubuğu düşür
 */
void dropRod(int index) {
  if (index >= 0 && index < SERVO_COUNT && !rodDropped[index]) {
    servos[index].write(SERVO_RELEASE_ANGLE);
    rodDropped[index] = true;
    droppedCount++;
    Serial.printf("[OYUN] Çubuk %d DÜŞTÜ! (Toplam: %d/%d)\n", index + 1,
                  droppedCount, SERVO_COUNT);
  }
}

/**
 * Her çubuk için rastgele düşme zamanı ata
 */
void assignRandomDropTimes() {
  unsigned long now = millis();

  Serial.println("[OYUN] Rastgele düşme zamanları atanıyor...");

  for (int i = 0; i < SERVO_COUNT; i++) {
    rodDropped[i] = false;
    // Her çubuk için farklı rastgele gecikme
    unsigned long randomDelay = random(MIN_DROP_DELAY_MS, MAX_DROP_DELAY_MS);
    rodDropTime[i] = now + randomDelay;
    Serial.printf("[OYUN] Çubuk %d: %lu ms sonra düşecek\n", i + 1,
                  randomDelay);
  }

  droppedCount = 0;
}

/**
 * Geri sayım sırasında LED ve buzzer kontrolü
 */
void handleCountdownFeedback(int secondsLeft) {
  digitalWrite(STATUS_LED_PIN, HIGH);

// Buzzer bip sesi (varsa)
#ifdef BUZZER_PIN
  tone(BUZZER_PIN, 1000, 100);
#endif

  Serial.printf("[GERİ SAYIM] %d...\n", secondsLeft);
  delay(100);
  digitalWrite(STATUS_LED_PIN, LOW);
}

/**
 * Oyun durumunu seri porta yazdır
 */
void printStateChange(GameState newState) {
  Serial.print("[STATE] ");
  switch (newState) {
  case STATE_IDLE:
    Serial.println("IDLE - Jeton bekleniyor...");
    break;
  case STATE_COIN_INSERTED:
    Serial.println("COIN_INSERTED - Buton bekleniyor...");
    break;
  case STATE_COUNTDOWN:
    Serial.println("COUNTDOWN - Geri sayım başladı!");
    break;
  case STATE_PLAYING:
    Serial.println("PLAYING - Oyun başladı!");
    break;
  case STATE_GAME_OVER:
    Serial.println("GAME_OVER - Oyun bitti!");
    break;
  case STATE_RESETTING:
    Serial.println("RESETTING - Sistem sıfırlanıyor...");
    break;
  }
}

/**
 * State değişikliği yap
 */
void changeState(GameState newState) {
  if (currentState != newState) {
    currentState = newState;
    printStateChange(newState);
  }
}

// ============================================
// SETUP
// ============================================
void setup() {
  // Seri haberleşme başlat
  Serial.begin(SERIAL_BAUD_RATE);
  delay(1000);

  Serial.println("=========================================");
  Serial.println("   ESP32 REFLEKS OYUN MAKİNESİ");
  Serial.println("=========================================");
  Serial.println();

  // Pin modları
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(COIN_SENSOR_PIN, INPUT);
  pinMode(START_BUTTON_PIN, INPUT_PULLUP);

#ifdef BUZZER_PIN
  pinMode(BUZZER_PIN, OUTPUT);
#endif

  // Jeton sensörü interrupt
  attachInterrupt(digitalPinToInterrupt(COIN_SENSOR_PIN), onCoinInserted,
                  RISING);

  // Servoları başlat
  initServos();

  // Random seed
  randomSeed(analogRead(0) + millis());

  // Başlangıç durumu
  changeState(STATE_IDLE);

  Serial.println();
  Serial.println("[HAZIR] Sistem hazır! Jeton atın...");
  Serial.println();
}

// ============================================
// MAIN LOOP
// ============================================
void loop() {
  unsigned long currentTime = millis();

  switch (currentState) {
  // -----------------------------------------
  // IDLE: Jeton bekleniyor
  // -----------------------------------------
  case STATE_IDLE:
    // LED yavaş yanıp sönsün
    if (currentTime - lastLedBlink > 1000) {
      digitalWrite(STATUS_LED_PIN, !digitalRead(STATUS_LED_PIN));
      lastLedBlink = currentTime;
    }

    // Jeton algılandı mı?
    if (coinDetected) {
      coinDetected = false;
      Serial.println("[JETON] Jeton algılandı!");
      digitalWrite(STATUS_LED_PIN, HIGH);
      changeState(STATE_COIN_INSERTED);
    }
    break;

  // -----------------------------------------
  // COIN_INSERTED: Buton bekleniyor
  // -----------------------------------------
  case STATE_COIN_INSERTED:
    // Buton kontrolü (active low - pullup)
    if (digitalRead(START_BUTTON_PIN) == LOW) {
      if (currentTime - lastButtonTime > DEBOUNCE_DELAY_MS) {
        lastButtonTime = currentTime;
        Serial.println("[BUTON] Start butonuna basıldı!");
        countdownStartTime = currentTime;
        countdownValue = COUNTDOWN_SECONDS;
        changeState(STATE_COUNTDOWN);
      }
    }
    break;

  // -----------------------------------------
  // COUNTDOWN: 5-4-3-2-1 geri sayım
  // -----------------------------------------
  case STATE_COUNTDOWN: {
    int elapsed = (currentTime - countdownStartTime) / 1000;
    int remaining = COUNTDOWN_SECONDS - elapsed;

    if (remaining != countdownValue && remaining >= 0) {
      countdownValue = remaining;
      handleCountdownFeedback(countdownValue);
    }

    // Geri sayım bitti mi?
    if (remaining <= 0) {
      Serial.println("[OYUN] BAŞLA!");

      // Başlangıç sinyali
      digitalWrite(STATUS_LED_PIN, HIGH);
#ifdef BUZZER_PIN
      tone(BUZZER_PIN, 2000, 500);
#endif

      // Rastgele düşme zamanlarını ata
      assignRandomDropTimes();
      changeState(STATE_PLAYING);
    }
    break;
  }

  // -----------------------------------------
  // PLAYING: Çubuklar düşüyor
  // -----------------------------------------
  case STATE_PLAYING:
    // LED hızlı yanıp sönsün
    if (currentTime - lastLedBlink > 100) {
      digitalWrite(STATUS_LED_PIN, !digitalRead(STATUS_LED_PIN));
      lastLedBlink = currentTime;
    }

    // Her çubuk için düşme zamanını kontrol et
    for (int i = 0; i < SERVO_COUNT; i++) {
      if (!rodDropped[i] && currentTime >= rodDropTime[i]) {
        dropRod(i);

// Kısa buzzer sesi
#ifdef BUZZER_PIN
        tone(BUZZER_PIN, 500, 50);
#endif
      }
    }

    // Tüm çubuklar düştü mü?
    if (droppedCount >= SERVO_COUNT) {
      gameOverTime = currentTime;
      changeState(STATE_GAME_OVER);
    }
    break;

  // -----------------------------------------
  // GAME_OVER: Oyun bitti, bekle
  // -----------------------------------------
  case STATE_GAME_OVER:
    // LED sabit yansın
    digitalWrite(STATUS_LED_PIN, HIGH);

// Game over bip sesi
#ifdef BUZZER_PIN
    if (currentTime - gameOverTime < 200) {
      tone(BUZZER_PIN, 800, 500);
    }
#endif

    // Bekleme süresi doldu mu?
    if (currentTime - gameOverTime > GAME_OVER_DELAY_MS) {
      changeState(STATE_RESETTING);
    }
    break;

  // -----------------------------------------
  // RESETTING: Servoları sıfırla
  // -----------------------------------------
  case STATE_RESETTING:
    resetAllRods();

// Hazır sinyali
#ifdef BUZZER_PIN
    tone(BUZZER_PIN, 1500, 200);
    delay(250);
    tone(BUZZER_PIN, 1500, 200);
#endif

    Serial.println();
    Serial.println("[HAZIR] Yeni oyun için jeton atın!");
    Serial.println();

    changeState(STATE_IDLE);
    break;
  }

  // Küçük gecikme (CPU kullanımını azalt)
  delay(10);
}
