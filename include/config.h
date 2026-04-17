// config.h

#ifndef CONFIG_H
#define CONFIG_H

// WiFi Credentials
extern const char *ssid;
extern const char *password;

// I2C Pins
#define I2C_SDA 14
#define I2C_SCL 15

// PCA9685 I2C Address
#define PCA9685_ADDR 0x40

// PCA9685 Channel Map
#define ENA_CH 8
#define IN1_CH 9
#define IN2_CH 10
#define ENB_CH 0
#define IN3_CH 3
#define IN4_CH 2

// Camera Pins
#define PWDN_GPIO_NUM  32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM   0
#define SIOD_GPIO_NUM  26
#define SIOC_GPIO_NUM  27
#define Y9_GPIO_NUM    35
#define Y8_GPIO_NUM    34
#define Y7_GPIO_NUM    39
#define Y6_GPIO_NUM    36
#define Y5_GPIO_NUM    21
#define Y4_GPIO_NUM    19
#define Y3_GPIO_NUM    18
#define Y2_GPIO_NUM     5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM  23
#define PCLK_GPIO_NUM  22

#endif // CONFIG_H
