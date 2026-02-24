/**
 * ESP32 Reflex Game Machine - Configuration
 * 
 * Tüm pin tanımları ve oyun parametreleri bu dosyada tanımlanmıştır.
 * Donanım konfigürasyonunu değiştirmek için bu dosyayı düzenleyin.
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================
// SERVO MOTOR PIN TANIMLARI
// ============================================
// 8 adet servo motor - yarım ay şeklinde dizilmiş çubuklar için
#define SERVO_COUNT 8

const int SERVO_PINS[SERVO_COUNT] = {
    13,  // Servo 1 (Sol uç)
    12,  // Servo 2
    14,  // Servo 3
    27,  // Servo 4
    26,  // Servo 5
    25,  // Servo 6
    33,  // Servo 7
    32   // Servo 8 (Sağ uç)
};

// Servo açı değerleri
#define SERVO_HOLD_ANGLE    0    // Çubuğu tutma pozisyonu (derece)
#define SERVO_RELEASE_ANGLE 90   // Çubuğu bırakma pozisyonu (derece)

// ============================================
// GİRİŞ PİN TANIMLARI
// ============================================
#define COIN_SENSOR_PIN     34   // Jeton sensörü (INPUT - sadece okuma)
#define START_BUTTON_PIN    35   // Start butonu (INPUT_PULLUP)

// ============================================
// ÇIKIŞ PİN TANIMLARI
// ============================================
#define STATUS_LED_PIN      2    // Built-in LED (mavi)
#define BUZZER_PIN          4    // Buzzer (opsiyonel)

// ============================================
// ZAMANLAMA PARAMETRELERİ
// ============================================
#define COUNTDOWN_SECONDS   5    // Geri sayım süresi (saniye)
#define MIN_DROP_DELAY_MS   1000 // Minimum çubuk düşme gecikmesi (ms)
#define MAX_DROP_DELAY_MS   5000 // Maksimum çubuk düşme gecikmesi (ms)
#define GAME_OVER_DELAY_MS  2000 // Oyun sonu bekleme süresi (ms)
#define RESET_DELAY_MS      500  // Servo reset gecikmesi (ms)

// ============================================
// DEBOUNCE AYARLARI
// ============================================
#define DEBOUNCE_DELAY_MS   50   // Buton debounce süresi (ms)
#define COIN_DEBOUNCE_MS    100  // Jeton sensör debounce süresi (ms)

// ============================================
// SERİ PORT AYARLARI
// ============================================
#define SERIAL_BAUD_RATE    115200

#endif // CONFIG_H
