#include <SPI.h>
  #include <LoRa.h>
  #include <ESP32Servo.h> // Library untuk Servo

  // --- PIN LORA (SESUAI GAMBAR ANDA) ---
  #define LORA_SS    5  // GPIO5 (D5) -> NSS
  #define LORA_RST   14 // GPIO14 (D14) -> RST
  #define LORA_DIO0  15  // GPIO2 (D2) -> DIO0
  // -----------------

  // --- PIN SENSOR & SERVO BARU ---
  #define SENSOR_PIN 34 // Pin "S" dari sensor HW-038 (ADC1_CH6)
  #define SERVO_PIN  12 // Pin sinyal (Oranye) dari Servo SG90
  // -----------------

  Servo myservo; // Buat objek servo

  // --- PENTING: KALIBRASI SENSOR ---
  // Nilai ini HARUS Anda sesuaikan.
  // Cek Serial Monitor saat sensor kering (catat angkanya)
  // Cek Serial Monitor saat sensor terendam penuh (catat angkanya)
  const int SENSOR_DRY = 0; // CONTOH: Nilai analog saat kering (misal 2500)
  const int SENSOR_WET = 4000; // CONTOH: Nilai analog saat terendam (misal 1200)
  // (Sensor ini bekerja terbalik, nilai turun saat basah, jadi DRY > WET)
  // -----------------


  void setup() {
    Serial.begin(115200);
    while (!Serial);
    Serial.println("LoRa Transmitter (Sensor Station)");

    // Setup LoRa
    LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
    if (!LoRa.begin(433E6)) { // HARUS SAMA DENGAN RECEIVER
      Serial.println("Starting LoRa failed!");
      while (1);
    }

    // Setup Servo
    myservo.attach(SERVO_PIN);
    myservo.write(0); // Mulai dari posisi 0 derajat
    
    // Setup Sensor Pin
    pinMode(SENSOR_PIN, INPUT); // Set pin sensor sebagai input
  }

  void loop() {
    // 1. Baca Sensor Ketinggian Air
    int rawValue = analogRead(SENSOR_PIN);
    
    // 2. Konversi ke Persentase (0-100%)
    // Gunakan map() untuk memetakan nilai kalibrasi Anda
    // Perhatikan: SENSOR_DRY ke SENSOR_WET dipetakan ke 0 -> 100
    long levelPercent = map(rawValue, SENSOR_DRY, SENSOR_WET, 0, 100);
    
    // Batasi nilai agar tetap 0-100 (jika ada pembacaan aneh)
    levelPercent = constrain(levelPercent, 0, 100);

    Serial.print("Raw: ");
    Serial.print(rawValue);
    Serial.print(" | Percent: ");
    Serial.print(levelPercent);
    Serial.println("%");
    
    // 3. Buat Paket Data (JSON)
    char jsonBuffer[50];
    // Format JSON: {"level": 50}
    snprintf(jsonBuffer, 50, "{\"level\":%d}", (int)levelPercent);

    // 4. Kirim Paket LoRa
    LoRa.beginPacket();
    LoRa.print(jsonBuffer);
    LoRa.endPacket();
    
    Serial.print("Sending packet: ");
    Serial.println(jsonBuffer);

    // 5. Gerakkan Servo (sebagai indikator "hidup")
    if (levelPercent >= 85) {
        myservo.write(90);
        delay(500);
      } else { 
        myservo.write(0);
        delay(500);
      }

    // Jeda total sekitar 10 detik (500+500ms servo + 8000ms delay)
    delay(5000); 
  }