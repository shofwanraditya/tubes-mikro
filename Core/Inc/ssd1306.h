#ifndef INC_SSD1306_H_
#define INC_SSD1306_H_

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

#define SSD1306_I2C_ADDR    (0x3C << 1)
#define SSD1306_WIDTH       128
#define SSD1306_HEIGHT      64

void SSD1306_Init(void);
void SSD1306_Clear(void);
void SSD1306_UpdateScreen(void);
void SSD1306_DrawPixel(uint8_t x, uint8_t y, bool color);
void SSD1306_DrawHLine(uint8_t x, uint8_t y, uint8_t w, bool color);
void SSD1306_DrawVLine(uint8_t x, uint8_t y, uint8_t h, bool color);
void SSD1306_DrawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool color);
void SSD1306_FillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool color);
void SSD1306_DrawChar(uint8_t x, uint8_t y, char ch, bool color);
void SSD1306_DrawString(uint8_t x, uint8_t y, const char *str, bool color);

#endif /* INC_SSD1306_H_ */
