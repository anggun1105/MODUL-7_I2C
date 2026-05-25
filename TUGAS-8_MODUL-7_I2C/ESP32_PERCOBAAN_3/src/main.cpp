#include <cstdio>
#include <cmath>
#include "esp_system.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "config.h"

// ===== I2C Master Initialization =====
static esp_err_t i2c_master_init(void)
{
    i2c_config_t conf = {};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = I2C_MASTER_SDA_IO;
    conf.scl_io_num = I2C_MASTER_SCL_IO;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = I2C_MASTER_FREQ_HZ;

    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) {
        return err;
    }

    return i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
}

// ===== I2C Read/Write Functions =====
static esp_err_t i2c_write_bytes(uint8_t addr, uint8_t reg, uint8_t *data, size_t len)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_write(cmd, data, len, true);
    i2c_master_stop(cmd);
    esp_err_t err = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    return err;
}

static esp_err_t i2c_read_bytes(uint8_t addr, uint8_t reg, uint8_t *data, size_t len)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_READ, true);
    
    if (len > 1) {
        i2c_master_read(cmd, data, len - 1, I2C_MASTER_ACK);
    }
    i2c_master_read_byte(cmd, data + len - 1, I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    
    esp_err_t err = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    return err;
}

// ===== LCD I2C Functions =====
// PCF8574 bit mapping: D7-D4=LCD data, D3=Backlight, D2=Enable, D1=RW(0), D0=RS
#define BACKLIGHT_ON    0x08
#define ENABLE_PIN      0x04
#define RW_PIN          0x02
#define RS_PIN          0x01

void lcd_write_nibble(uint8_t nibble, uint8_t rs)
{
    // Prepare byte with upper 4 bits of nibble, backlight on, and control bits
    uint8_t byte = (nibble & 0xF0) | BACKLIGHT_ON;
    if (rs) byte |= RS_PIN;  // RS=1 for data, RS=0 for command
    
    // Send with Enable LOW
    i2c_write_bytes(LCD_ADDR, 0, &byte, 1);
    vTaskDelay(2 / portTICK_PERIOD_MS);
    
    // Send with Enable HIGH
    byte |= ENABLE_PIN;
    i2c_write_bytes(LCD_ADDR, 0, &byte, 1);
    vTaskDelay(2 / portTICK_PERIOD_MS);
    
    // Send with Enable LOW
    byte &= ~ENABLE_PIN;
    i2c_write_bytes(LCD_ADDR, 0, &byte, 1);
    vTaskDelay(2 / portTICK_PERIOD_MS);
}

void lcd_write_cmd(uint8_t cmd)
{
    // Send upper nibble
    lcd_write_nibble(cmd & 0xF0, 0);
    vTaskDelay(1 / portTICK_PERIOD_MS);
    // Send lower nibble
    lcd_write_nibble((cmd << 4) & 0xF0, 0);
    vTaskDelay(3 / portTICK_PERIOD_MS);
}

void lcd_write_data(uint8_t data)
{
    // Send upper nibble with RS=1
    lcd_write_nibble(data & 0xF0, 1);
    vTaskDelay(1 / portTICK_PERIOD_MS);
    // Send lower nibble with RS=1
    lcd_write_nibble((data << 4) & 0xF0, 1);
    vTaskDelay(2 / portTICK_PERIOD_MS);
}

void lcd_init(void)
{
    vTaskDelay(150 / portTICK_PERIOD_MS);  // Wait for LCD power-up
    
    // Initialize in 4-bit mode according to HD44780 datasheet
    // First, send 3 times 0x30 (8-bit mode) to ensure initialization
    lcd_write_nibble(0x30, 0);
    vTaskDelay(20 / portTICK_PERIOD_MS);
    
    lcd_write_nibble(0x30, 0);
    vTaskDelay(20 / portTICK_PERIOD_MS);
    
    lcd_write_nibble(0x30, 0);
    vTaskDelay(20 / portTICK_PERIOD_MS);
    
    // Now set to 4-bit mode (send 0x20)
    lcd_write_nibble(0x20, 0);
    vTaskDelay(20 / portTICK_PERIOD_MS);
    
    // Now use 8-bit command format (two nibbles)
    lcd_write_cmd(0x28);  // 4-bit mode, 2 lines, 5x8 font
    vTaskDelay(10 / portTICK_PERIOD_MS);
    
    lcd_write_cmd(0x08);  // Display OFF
    vTaskDelay(10 / portTICK_PERIOD_MS);
    
    lcd_write_cmd(0x01);  // Clear display
    vTaskDelay(20 / portTICK_PERIOD_MS);
    
    lcd_write_cmd(0x06);  // Entry mode: increment cursor, no shift
    vTaskDelay(10 / portTICK_PERIOD_MS);
    
    lcd_write_cmd(0x0C);  // Display ON, cursor OFF, no blink
    vTaskDelay(10 / portTICK_PERIOD_MS);
}

void lcd_set_cursor(uint8_t row, uint8_t col)
{
    uint8_t addr = (row == 0) ? col : 0x40 + col;
    lcd_write_cmd(0x80 | addr);
}

void lcd_print(const char *str)
{
    while (*str) {
        lcd_write_data((uint8_t)*str++);
    }
}

void lcd_clear(void)
{
    lcd_write_cmd(0x01);  // Clear display command
    vTaskDelay(5 / portTICK_PERIOD_MS);
}

// ===== MPU-6050 Functions =====
esp_err_t mpu6050_init(void)
{
    // Wake up MPU-6050
    uint8_t data = 0x00;
    esp_err_t err = i2c_write_bytes(MPU6050_ADDR, MPU6050_REG_PWR_MGMT_1, &data, 1);
    vTaskDelay(100 / portTICK_PERIOD_MS);
    
    return err;
}

void mpu6050_read_data(int16_t *accel_x, int16_t *accel_y, int16_t *accel_z,
                       int16_t *gyro_x, int16_t *gyro_y, int16_t *gyro_z,
                       int16_t *temp)
{
    uint8_t data[14] = {0};
    i2c_read_bytes(MPU6050_ADDR, MPU6050_REG_ACCEL_XOUT_H, data, 14);
    
    *accel_x = (int16_t)(data[0] << 8 | data[1]);
    *accel_y = (int16_t)(data[2] << 8 | data[3]);
    *accel_z = (int16_t)(data[4] << 8 | data[5]);
    *temp = (int16_t)(data[6] << 8 | data[7]);
    *gyro_x = (int16_t)(data[8] << 8 | data[9]);
    *gyro_y = (int16_t)(data[10] << 8 | data[11]);
    *gyro_z = (int16_t)(data[12] << 8 | data[13]);
}

float mpu6050_get_temperature(int16_t temp_raw)
{
    return (temp_raw / 340.0f) + 36.53f;
}

// ===== Main Application =====
extern "C" void app_main(void)
{
    printf("\n========================================\n");
    printf("ESP32 I2C: MPU-6050 + LCD16x2\n");
    printf("SDA: GPIO21, SCL: GPIO22\n");
    printf("I2C Frequency: 100kHz\n");
    printf("LCD Address: 0x27\n");
    printf("MPU-6050 Address: 0x68\n");
    printf("========================================\n\n");
    
    // Initialize I2C bus
    esp_err_t err = i2c_master_init();
    if (err != ESP_OK) {
        printf("I2C init failed: %d\n", err);
        return;
    }
    printf("✓ I2C initialized\n");
    vTaskDelay(500 / portTICK_PERIOD_MS);
    
    // Initialize LCD
    printf("Initializing LCD...\n");
    lcd_init();
    vTaskDelay(200 / portTICK_PERIOD_MS);
    lcd_clear();
    vTaskDelay(200 / portTICK_PERIOD_MS);
    
    lcd_set_cursor(0, 0);
    lcd_print("ESP32 Ready");
    vTaskDelay(2000 / portTICK_PERIOD_MS);
    
    // Initialize MPU-6050
    printf("Initializing MPU-6050...\n");
    err = mpu6050_init();
    if (err == ESP_OK) {
        printf("✓ MPU-6050 initialized\n");
        lcd_clear();
        vTaskDelay(100 / portTICK_PERIOD_MS);
        lcd_set_cursor(0, 0);
        lcd_print("MPU6050 OK");
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    } else {
        printf("✗ MPU-6050 init failed: %d\n", err);
        lcd_clear();
        vTaskDelay(100 / portTICK_PERIOD_MS);
        lcd_set_cursor(0, 0);
        lcd_print("MPU Error");
        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
    
    // Main loop
    int16_t accel_x, accel_y, accel_z;
    int16_t gyro_x, gyro_y, gyro_z;
    int16_t temp_raw;
    char buffer[17];
    
    printf("\nReading sensor data...\n\n");
    
    while (1) {
        mpu6050_read_data(&accel_x, &accel_y, &accel_z, &gyro_x, &gyro_y, &gyro_z, &temp_raw);
        
        float ax = accel_x / 16384.0f;
        float ay = accel_y / 16384.0f;
        float az = accel_z / 16384.0f;
        float gx = gyro_x / 131.0f;
        float gy = gyro_y / 131.0f;
        float gz = gyro_z / 131.0f;
        float temp = mpu6050_get_temperature(temp_raw);
        
        // Display on LCD - Row 0: Acceleration
        lcd_clear();
        vTaskDelay(50 / portTICK_PERIOD_MS);
        lcd_set_cursor(0, 0);
        snprintf(buffer, sizeof(buffer), "Ax:%.2f", ax);
        lcd_print(buffer);
        
        // Display on LCD - Row 1: Gyroscope & Temp
        lcd_set_cursor(1, 0);
        snprintf(buffer, sizeof(buffer), "T:%.1f", temp);
        lcd_print(buffer);
        
        // Print to console
        printf("Accel(g): X=%.2f Y=%.2f Z=%.2f | Gyro(°/s): X=%.2f Y=%.2f Z=%.2f | Temp=%.1f°C\n",
               ax, ay, az, gx, gy, gz, temp);
        
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}
