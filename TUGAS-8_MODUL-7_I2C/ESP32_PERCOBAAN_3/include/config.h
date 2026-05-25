#ifndef CONFIG_H
#define CONFIG_H

// ESP32 Configuration
#define UART_BAUDRATE   115200

// I2C Bus Configuration
#define I2C_MASTER_SDA_IO   21      // GPIO21 for SDA
#define I2C_MASTER_SCL_IO   22      // GPIO22 for SCL
#define I2C_MASTER_NUM      (i2c_port_t)0  // I2C port number
#define I2C_MASTER_FREQ_HZ  50000   // I2C clock frequency (50kHz for stability)

// MPU-6050 Sensor Configuration
#define MPU6050_ADDR        0x68    // MPU-6050 I2C address
#define MPU6050_REG_WHOAMI  0x75    // WHO_AM_I register

// LCD16x2 I2C Configuration
#define LCD_ADDR            0x27    // LCD I2C address (common: 0x27 or 0x3F)
#define LCD_COLS            16      // LCD columns
#define LCD_ROWS            2       // LCD rows

// MPU-6050 Registers
#define MPU6050_REG_ACCEL_XOUT_H    0x3B
#define MPU6050_REG_ACCEL_XOUT_L    0x3C
#define MPU6050_REG_ACCEL_YOUT_H    0x3D
#define MPU6050_REG_ACCEL_YOUT_L    0x3E
#define MPU6050_REG_ACCEL_ZOUT_H    0x3F
#define MPU6050_REG_ACCEL_ZOUT_L    0x40
#define MPU6050_REG_TEMP_OUT_H      0x41
#define MPU6050_REG_TEMP_OUT_L      0x42
#define MPU6050_REG_GYRO_XOUT_H     0x43
#define MPU6050_REG_GYRO_XOUT_L     0x44
#define MPU6050_REG_GYRO_YOUT_H     0x45
#define MPU6050_REG_GYRO_YOUT_L     0x46
#define MPU6050_REG_GYRO_ZOUT_H     0x47
#define MPU6050_REG_GYRO_ZOUT_L     0x48
#define MPU6050_REG_PWR_MGMT_1      0x6B
#define MPU6050_REG_PWR_MGMT_2      0x6C

#endif // CONFIG_H
