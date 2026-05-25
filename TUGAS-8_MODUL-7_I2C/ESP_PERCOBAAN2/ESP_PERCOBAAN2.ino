#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Inisialisasi LCD I2C pada alamat 0x27, 16 kolom, 2 baris
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Deklarasi I2C Slave menggunakan hardware I2C bus kedua (Wire1)
TwoWire I2C_Slave = TwoWire(1);

// Alamat dan Pin untuk Slave
#define I2C_SLAVE_ADDR 0x08
#define SDA_SLAVE 32  // GPIO32 untuk SDA
#define SCL_SLAVE 33  // GPIO33 untuk SCL

String receivedText = "Menunggu Data...";
bool newData = false;
int messageCount = 0;

// Fungsi Interrupt saat ada data masuk dari Master
void onReceive(int len) {
  String tempText = "";
  // Baca semua data yang dikirim dari I2C Master
  while (I2C_Slave.available()) {
    char c = I2C_Slave.read();
    tempText += c;
  }
  
  receivedText = tempText;
  messageCount++;
  newData = true;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\nESP32 I2C Slave - KELOMPOK 5");
  Serial.println("============================");

  // 1. Setup I2C Bus 0 (Wire) untuk LCD (Default: SDA=21, SCL=22)
  Wire.begin();
  
  // Inisialisasi LCD
  lcd.init();
  lcd.backlight();
  
  // Menampilkan Booting Awal
  lcd.setCursor(0, 0);
  lcd.print("KELOMPOK 5");
  lcd.setCursor(0, 1);
  lcd.print("Menunggu Data...");
  
  Serial.println("LCD initialized on default pins (21/22)");
  delay(2000);

  // 2. Setup I2C Bus 1 (Wire1) untuk menerima data dari Master STM32
  I2C_Slave.onReceive(onReceive);
  // Parameter: alamat, SDA pin, SCL pin, clock frequency
  I2C_Slave.begin(I2C_SLAVE_ADDR, SDA_SLAVE, SCL_SLAVE, 100000);
  
  Serial.print("I2C Slave started at address: 0x");
  Serial.println(I2C_SLAVE_ADDR, HEX);
  Serial.println("Slave pins: SDA=GPIO32, SCL=GPIO33");
  Serial.println("Ready to receive from Master (STM32)");
}

void loop() {
  // Jika ada data baru yang dipicu oleh interrupt onReceive()
  if (newData) {
    lcd.clear();
    
    // Baris 1: Menampilkan Identitas Kelompok
    lcd.setCursor(3, 0);
    lcd.print("KELOMPOK 5");
    
    // Baris 2: Menampilkan teks dari Master (maksimal 16 karakter)
    lcd.setCursor(0, 1);
    String displayText = receivedText;
    if (displayText.length() > 16) {
      displayText = displayText.substring(0, 16);
    }
    lcd.print(displayText);
    
    // Debug via Serial Monitor
    Serial.print("[Message #");
    Serial.print(messageCount);
    Serial.print("] Received: ");
    Serial.println(receivedText);
    
    // Reset flag
    newData = false;
  }
  
  delay(10);
}
