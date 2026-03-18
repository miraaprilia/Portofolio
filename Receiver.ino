#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Arduino_JSON.h>

// --- GANTI INI (WiFi) ---
const char* ssid = "Kelompok 6";
const char* password = "9999999999";
// -----------------

// --- PIN LORA (SESUAI GAMBAR ANDA) ---
#define LORA_SS    5  // GPIO5 (D5) -> NSS
#define LORA_RST   14 // GPIO14 (D14) -> RST
#define LORA_DIO0  2  // GPIO2 (D2) -> DIO0
// -----------------

// Detail MQTT Broker
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_topic = "esp32/workshop/data"; // Topic MQTT

WiFiClient espClient;
PubSubClient client(espClient);

// Variabel global untuk menampung pesan LoRa
volatile bool loraDataReceived = false;
String loraMessage = "";
int loraRssi = 0;

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    String clientId = "ESP32-Gateway-";
    clientId += String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

// FUNGSI BARU: Dipanggil saat paket LoRa diterima
void onReceive(int packetSize) {
  if (packetSize == 0) return; // Tidak ada paket

  // Baca paket
  loraMessage = "";
  while (LoRa.available()) {
    loraMessage += (char)LoRa.read();
  }
  
  loraRssi = LoRa.packetRssi();
  loraDataReceived = true; // Set flag bahwa kita punya data baru

  Serial.print("LoRa Received: '");
  Serial.print(loraMessage);
  Serial.print("' with RSSI: ");
  Serial.println(loraRssi);
}

void setup() {
  Serial.begin(115200);
  while (!Serial); // Tunggu serial monitor
  Serial.println("LoRa MQTT Gateway");

  // Setup WiFi dan MQTT
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);

  // Setup LoRa
  Serial.println("Initializing LoRa...");
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  
  if (!LoRa.begin(433E6)) { // Harus sama dengan Transmitter
    Serial.println("Starting LoRa failed!");
    while (1);
  }
  Serial.println("LoRa Initialized.");

  // Siapkan mode receiver dan daftarkan fungsi callback
  LoRa.onReceive(onReceive);
  LoRa.receive();
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Cek apakah ada data baru dari LoRa (dari fungsi onReceive)
  if (loraDataReceived) {
    loraDataReceived = false; // Reset flag

    // --- Parsing JSON dari LoRa ---
    JSONVar loraData = JSON.parse(loraMessage);

    if (JSON.typeof(loraData) == "undefined") {
      Serial.println("Failed to parse LoRa JSON");
      LoRa.receive(); // Kembali ke mode receive
      return;
    }

    // Tambahkan data RSSI ke objek JSON
    loraData["rssi"] = loraRssi;

    // Ubah kembali menjadi string untuk dikirim ke MQTT
    String mqttPayload = JSON.stringify(loraData);
    
    // Publikasi JSON lengkap ke MQTT
    if (client.publish(mqtt_topic, mqttPayload.c_str())) {
      Serial.print("Published to MQTT: ");
      Serial.println(mqttPayload);
    } else {
      Serial.println("MQTT Publish Failed.");
    }
    
    // Kembalikan LoRa ke mode receive
    LoRa.receive();
  }
}