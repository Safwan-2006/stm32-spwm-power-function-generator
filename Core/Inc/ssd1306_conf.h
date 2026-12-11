#ifndef __SSD1306_CONF_H__
#define __SSD1306_CONF_H__

#define STM32G0

#define SSD1306_USE_I2C
#define SSD1306_I2C_PORT        hi2c1
#define SSD1306_I2C_ADDR        (0x3C << 1)   /* use (0x3D << 1) if the scan finds 0x3D */

#define SSD1306_WIDTH           128
#define SSD1306_HEIGHT          64            /* 32 for 0.91" modules */

#define SSD1306_INCLUDE_FONT_6x8
#define SSD1306_INCLUDE_FONT_7x10
#define SSD1306_INCLUDE_FONT_11x18

#endif
