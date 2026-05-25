#include <Arduino.h>
#include <Wire.h>

#define SLAVE_ADDR 0x08 // Alamat STM32 (Slave)
#define BUTTON_PIN 4    // Tombol dipindah ke GPIO 4 di ESP32
#define LED_PIN 2       // LED built-in ESP32 (warna biru)

String messages[] = {
  "Proses: I2C OK  ",
  "KELOMPOK 5      ",
  "Testing I2C...  ",
  "Data Received OK",
  "System Running  "
};
int messageCount = sizeof(messages) / sizeof(messages[0]);
int currentMessage = 0;
int counter = 0;

unsigned long lastButtonPress = 0;
unsigned long lastSend = 0;

void setup() {
  Serial.begin(115200);
  
  // Inisialisasi I2C ESP32 sebagai Master (Default SDA=21, SCL=22)
  Wire.begin(); 
  
  // Setup Button input (active LOW dengan pull-up internal ESP32)
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  // Setup LED untuk visual feedback
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);  // LED off (ESP32 active HIGH)
  
  delay(1000);
  Serial.println("\nESP32 Master Ready - KELOMPOK 5");
}

void loop() {
  // ===== KONTROL TOMBOL =====
  if (digitalRead(BUTTON_PIN) == LOW) {
    if (millis() - lastButtonPress > 300) {  // Debounce 300ms
      lastButtonPress = millis();
      
      currentMessage++;
      if (currentMessage >= messageCount) {
        currentMessage = 0;
      }
      
      // Blink LED ESP32
      digitalWrite(LED_PIN, HIGH);  
      delay(150);
      digitalWrite(LED_PIN, LOW);  
    }
  }

  // ===== AUTO-SEND SETIAP 2 DETIK =====
  if (millis() - lastSend > 2000) {
    lastSend = millis();
    
    // Buat pesan dengan counter
    String pesan = messages[currentMessage];
    if (counter < 10) pesan += " #" + String(counter);
    
    Serial.print("Mengirim ke STM32: ");
    Serial.println(pesan);

    // Kirim data ke STM32 via I2C
    Wire.beginTransmission(SLAVE_ADDR); 
    Wire.print(pesan);                  
    Wire.endTransmission();
    
    // Toggle LED
    digitalWrite(LED_PIN, digitalRead(LED_PIN) == LOW ? HIGH : LOW);
    
    counter++;
    if(counter > 99) counter = 0; 
  }
}