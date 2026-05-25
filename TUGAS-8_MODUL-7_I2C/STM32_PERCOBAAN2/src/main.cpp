#include <Arduino.h>
#include <Wire.h>

#define SLAVE_ADDR 0x08 // Alamat I2C ESP32 Slave
#define BUTTON_PIN PA0  // Tombol di PA0 (tekan untuk ganti pesan)
#define LED_PIN PC13    // LED built-in Blue Pill

// Array pesan yang bisa dikirim (max 16 char untuk LCD 16x2)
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
  // Inisialisasi I2C sebagai Master
  Wire.begin(); 
  
  // Setup Button input (active LOW dengan pull-up)
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  // Setup LED untuk visual feedback
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);  // LED off (active LOW pada Blue Pill)
  
  delay(1000);
}

void loop() {
  // ===== KONTROL TOMBOL =====
  // Tekan tombol untuk berganti ke pesan berikutnya
  if (digitalRead(BUTTON_PIN) == LOW) {
    if (millis() - lastButtonPress > 300) {  // Debounce 300ms
      lastButtonPress = millis();
      
      // Pindah ke pesan berikutnya
      currentMessage++;
      if (currentMessage >= messageCount) {
        currentMessage = 0;
      }
      
      // Blink LED untuk feedback
      digitalWrite(LED_PIN, LOW);   // LED nyala
      delay(150);
      digitalWrite(LED_PIN, HIGH);  // LED mati
    }
  }

  // ===== AUTO-SEND SETIAP 2 DETIK =====
  if (millis() - lastSend > 2000) {
    lastSend = millis();
    
    // Buat pesan dengan counter
    String pesan = messages[currentMessage];
    if (counter < 10) pesan += " #" + String(counter);
    
    // Kirim data ke ESP32 via I2C
    Wire.beginTransmission(SLAVE_ADDR); 
    Wire.print(pesan);                  
    Wire.endTransmission();
    
    // Toggle LED untuk visual feedback setiap kali kirim
    digitalWrite(LED_PIN, digitalRead(LED_PIN) == LOW ? HIGH : LOW);
    
    counter++;
    if(counter > 99) counter = 0; 
  }
}