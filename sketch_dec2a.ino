#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <MPU6050_light.h> 

// --- KONFIGURASI PIN ---
const int PIN_BUTTON = 2;
const int PIN_BUZZER = 3;

// Konfigurasi LED
const int PIN_LED_MERAH = 4;  
const int PIN_LED_HIJAU = 6;  
const int PIN_LED_KUNING = 5; 

// --- KONFIGURASI AMBANG BATAS ---
const float SUDUT_BUNGKUK = 15.0; 
const unsigned long DURASI_BATAS = 10000; // 10 Detik

// --- OBJEK ---
LiquidCrystal_I2C lcd(0x27, 16, 2);
MPU6050 mpu(Wire); 

// --- VARIABEL ---
unsigned long waktuMulaiBungkuk = 0;
bool sedangBungkuk = false;
bool alarmAktif = false;
unsigned long timerSerial = 0;
unsigned long timerLCD = 0; // Variabel baru agar LCD tidak berat
bool systemAktif = false; 

void setup() {
  Serial.begin(9600);
  Wire.begin(); 

  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_MERAH, OUTPUT);
  pinMode(PIN_LED_HIJAU, OUTPUT);
  pinMode(PIN_LED_KUNING, OUTPUT);
  
  lcd.init();
  lcd.backlight();
  
  // Matikan semua LED dulu
  matikanSemuaLED();
  
  mpu.setAddress(0x69); 
  byte status = mpu.begin();
  if(status != 0){
    lcd.setCursor(0, 0); lcd.print("MPU Error");
    while(1); 
  }
  
  lcd.setCursor(0, 0); lcd.print("Kalibrasi...");
  delay(1000);
  mpu.calcOffsets(); 
  
  tampilanStandby(); 
}

void loop() {
  mpu.update(); // Update sensor secepat mungkin

  // --- LOGIKA STANDBY ---
  if (!systemAktif) {
    if (digitalRead(PIN_BUTTON) == LOW) {
      systemAktif = true; 
      lcd.clear();
      lcd.setCursor(0,0); lcd.print("Sistem Dimulai!");
      delay(1000); 
      tampilanNormal();
      while(digitalRead(PIN_BUTTON) == LOW); 
    }
    return; 
  }

  // --- LOGIKA UTAMA (MONITORING) ---
  
  // 1. Tombol Reset Manual
  if (digitalRead(PIN_BUTTON) == LOW) {
    resetSistem();
    delay(200);
  }

  // 2. Baca Sudut
  float pitch = mpu.getAngleY(); 

  // Debugging (Cek Serial Monitor untuk lihat sudut asli)
  if(millis() - timerSerial > 500){
    Serial.print("Pitch: "); Serial.println(pitch);
    timerSerial = millis();
  }

  // 3. LOGIKA DETEKSI
  // Jika Sudut MELEBIHI batas (Bungkuk)
  if (abs(pitch) > SUDUT_BUNGKUK) {
    
    // A. Deteksi Awal (Transisi dari Normal ke Bungkuk)
    if (!sedangBungkuk) {
      sedangBungkuk = true;
      waktuMulaiBungkuk = millis();
      
      lcd.clear();
      lcd.setCursor(0, 0); lcd.print("JANGAN BUNGKUK!");
      
      // Nyalakan Kuning, Matikan yg lain
      digitalWrite(PIN_LED_HIJAU, LOW);
      digitalWrite(PIN_LED_KUNING, HIGH); 
      digitalWrite(PIN_LED_MERAH, LOW);
    }

    // Hitung durasi bungkuk
    unsigned long durasiSekarang = millis() - waktuMulaiBungkuk;
    
    // B. Fase Warning (Countdown)
    if (!alarmAktif) {
        // --- PERBAIKAN: Update LCD tiap 1 detik saja agar tidak lag ---
        if (millis() - timerLCD > 1000) {
            lcd.setCursor(0, 1);
            lcd.print("Waktu: ");
            lcd.print((DURASI_BATAS - durasiSekarang) / 1000);
            lcd.print(" s   ");
            timerLCD = millis();
        }

        // Bunyi beep pendek tiap 5 detik
        if (durasiSekarang > 1000 && (durasiSekarang % 5000 < 200)) {
           digitalWrite(PIN_BUZZER, HIGH);
        } else {
           digitalWrite(PIN_BUZZER, LOW);
        }
    }

    // C. Fase Alarm (Lebih dari 10 detik)
    if (durasiSekarang > DURASI_BATAS) {
      if (!alarmAktif) {
        alarmAktif = true;
        lcd.clear();
        lcd.setCursor(0, 0); lcd.print("TERLALU LAMA");
        lcd.setCursor(0, 1); lcd.print("BUNGKUK !!!");
        
        digitalWrite(PIN_LED_HIJAU, LOW);
        digitalWrite(PIN_LED_KUNING, LOW);
        digitalWrite(PIN_LED_MERAH, HIGH);
        
        digitalWrite(PIN_BUZZER, HIGH); // Bunyi terus
      }
    }

  } 
  // 4. JIKA POSISI KEMBALI NORMAL (PITCH < 15)
  else {
    // Jika sistem masih berpikir sedang bungkuk (Status sebelumnya bungkuk)
    if (sedangBungkuk) {
      // Langsung reset semuanya
      resetSistem();
    }
  }
}

// --- FUNGSI PENDUKUNG ---

void tampilanStandby() {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("SIAP MULAI");
  lcd.setCursor(0, 1); lcd.print("Tekan Tombol->");
  matikanSemuaLED();
}

void resetSistem() {
  sedangBungkuk = false;
  alarmAktif = false;
  
  // Pastikan buzzer mati
  digitalWrite(PIN_BUZZER, LOW);
  
  // Balik ke tampilan normal
  tampilanNormal();
}

void tampilanNormal() {
  // Logic LED Normal (Hijau ON)
  digitalWrite(PIN_LED_HIJAU, HIGH); 
  digitalWrite(PIN_LED_KUNING, LOW);
  digitalWrite(PIN_LED_MERAH, LOW);

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Posisi Normal");
  lcd.setCursor(0, 1); lcd.print("Silakan Duduk");
}

void matikanSemuaLED() {
  digitalWrite(PIN_LED_HIJAU, LOW);
  digitalWrite(PIN_LED_KUNING, LOW);
  digitalWrite(PIN_LED_MERAH, LOW);
}