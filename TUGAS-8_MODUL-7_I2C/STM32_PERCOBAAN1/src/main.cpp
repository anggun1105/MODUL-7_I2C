#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// 1. Inisialisasi LCD pada I2C1 (Bawaan: SDA=PB7, SCL=PB6)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// 2. Deklarasi I2C2 untuk menjadi SLAVE (Menerima dari ESP32)
// STM32 memiliki jalur I2C2 di pin PB11 (SDA) dan PB10 (SCL)
TwoWire I2C_Slave(PB11, PB10); 
#define SLAVE_ADDR 0x08

String receivedText = "Menunggu...";
bool newData = false;

// Fungsi Interrupt saat ada data masuk dari ESP32
void onReceive(int len) {
  String tempText = "";
  while (I2C_Slave.available()) {
    char c = I2C_Slave.read();
    tempText += c;
  }
  
  receivedText = tempText;
  newData = true;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // --- SETUP LCD (I2C1 / MASTER) ---
  Wire.begin(); 
  lcd.init();
  lcd.backlight();
  
  lcd.setCursor(3, 0);
  lcd.print("KELOMPOK 5");
  lcd.setCursor(0, 1);
  lcd.print("Menunggu ESP32..");

  // --- SETUP ESP32 RECEIVER (I2C2 / SLAVE) ---
  I2C_Slave.begin(SLAVE_ADDR);
  I2C_Slave.onReceive(onReceive);
}

void loop() {
  // Jika ada data baru dari ESP32
  if (newData) {
    lcd.clear();
    
    // Baris 1: Identitas Kelompok
    lcd.setCursor(3, 0); 
    lcd.print("KELOMPOK 5");
    
    // Baris 2: Menampilkan teks dari ESP32
    lcd.setCursor(0, 1);
    String displayText = receivedText;
    
    // Bersihkan spasi berlebih agar counter tidak terpotong
    displayText.replace("   ", " "); 
    displayText.replace("  ", " ");
    
    if (displayText.length() > 16) {
      displayText = displayText.substring(0, 16);
    }
    lcd.print(displayText);
    
    newData = false;
  }
  
  delay(10);
}