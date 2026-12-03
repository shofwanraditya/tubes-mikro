#include "ssd1306.h"
#include <string.h>

extern I2C_HandleTypeDef hi2c1;

static uint8_t ssd1306_buffer[SSD1306_WIDTH * SSD1306_HEIGHT / 8];

/* Font ASCII 5x7 (karakter spasi ' ' [32] hingga 'Z' [90]) */
static const uint8_t font5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // ' ' (32)
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // '!' (33)
    {0x00, 0x07, 0x00, 0x07, 0x00}, // '"' (34)
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // '#' (35)
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // '$' (36)
    {0x23, 0x13, 0x08, 0x64, 0x62}, // '%' (37)
    {0x36, 0x49, 0x55, 0x22, 0x50}, // '&' (38)
    {0x00, 0x05, 0x03, 0x00, 0x00}, // ''' (39)
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // '(' (40)
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // ')' (41)
    {0x14, 0x08, 0x3E, 0x08, 0x14}, // '*' (42)
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // '+' (43)
    {0x00, 0x50, 0x30, 0x00, 0x00}, // ',' (44)
    {0x08, 0x08, 0x08, 0x08, 0x08}, // '-' (45)
    {0x00, 0x60, 0x60, 0x00, 0x00}, // '.' (46)
    {0x20, 0x10, 0x08, 0x04, 0x02}, // '/' (47)
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // '0' (48)
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // '1' (49)
    {0x42, 0x61, 0x51, 0x49, 0x46}, // '2' (50)
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // '3' (51)
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // '4' (52)
    {0x27, 0x45, 0x45, 0x45, 0x39}, // '5' (53)
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // '6' (54)
    {0x01, 0x71, 0x09, 0x05, 0x03}, // '7' (55)
    {0x36, 0x49, 0x49, 0x49, 0x36}, // '8' (56)
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // '9' (57)
    {0x00, 0x36, 0x36, 0x00, 0x00}, // ':' (58)
    {0x00, 0x56, 0x36, 0x00, 0x00}, // ';' (59)
    {0x08, 0x14, 0x22, 0x41, 0x00}, // '<' (60)
    {0x14, 0x14, 0x14, 0x14, 0x14}, // '=' (61)
    {0x00, 0x41, 0x22, 0x14, 0x08}, // '>' (62)
    {0x02, 0x01, 0x51, 0x09, 0x06}, // '?' (63)
    {0x32, 0x49, 0x79, 0x41, 0x3E}, // '@' (64)
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // 'A' (65)
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // 'B' (66)
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // 'C' (67)
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // 'D' (68)
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // 'E' (69)
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // 'F' (70)
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // 'G' (71)
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // 'H' (72)
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // 'I' (73)
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // 'J' (74)
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // 'K' (75)
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // 'L' (76)
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // 'M' (77)
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // 'N' (78)
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // 'O' (79)
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // 'P' (80)
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // 'Q' (81)
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // 'R' (82)
    {0x46, 0x49, 0x49, 0x49, 0x31}, // 'S' (83)
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // 'T' (84)
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // 'U' (85)
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // 'V' (86)
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // 'W' (87)
    {0x63, 0x14, 0x08, 0x14, 0x63}, // 'X' (88)
    {0x07, 0x08, 0x70, 0x08, 0x07}, // 'Y' (89)
    {0x61, 0x51, 0x49, 0x45, 0x43}  // 'Z' (90)
};

static void SSD1306_WriteCommand(uint8_t cmd) {
    HAL_I2C_Mem_Write(&hi2c1, SSD1306_I2C_ADDR, 0x00, 1, &cmd, 1, 100);
}

void SSD1306_Init(void) {
    HAL_Delay(100);

    SSD1306_WriteCommand(0xAE); // Display OFF
    SSD1306_WriteCommand(0x20); // Memory Addressing Mode
    SSD1306_WriteCommand(0x00); // Horizontal Addressing Mode
    SSD1306_WriteCommand(0xB0); // Page Start Address
    SSD1306_WriteCommand(0xC8); // COM Output Scan Direction
    SSD1306_WriteCommand(0x00); // Low Column Address
    SSD1306_WriteCommand(0x10); // High Column Address
    SSD1306_WriteCommand(0x40); // Start Line Address
    SSD1306_WriteCommand(0x81); // Contrast Control
    SSD1306_WriteCommand(0xFF);
    SSD1306_WriteCommand(0xA1); // Segment Re-map
    SSD1306_WriteCommand(0xA6); // Normal Display
    SSD1306_WriteCommand(0xA8); // Multiplex Ratio
    SSD1306_WriteCommand(0x3F);
    SSD1306_WriteCommand(0xA4); // Output follows RAM
    SSD1306_WriteCommand(0xD3); // Display Offset
    SSD1306_WriteCommand(0x00);
    SSD1306_WriteCommand(0xD5); // Display Clock Divide Ratio
    SSD1306_WriteCommand(0xF0);
    SSD1306_WriteCommand(0xD9); // Pre-charge Period
    SSD1306_WriteCommand(0x22);
    SSD1306_WriteCommand(0xDA); // COM Pins Hardware Config
    SSD1306_WriteCommand(0x12);
    SSD1306_WriteCommand(0xDB); // VCOMH Deselect Level
    SSD1306_WriteCommand(0x20);
    SSD1306_WriteCommand(0x8D); // Charge Pump
    SSD1306_WriteCommand(0x14);
    SSD1306_WriteCommand(0xAF); // Display ON

    SSD1306_Clear();
    SSD1306_UpdateScreen();
}

void SSD1306_Clear(void) {
    memset(ssd1306_buffer, 0x00, sizeof(ssd1306_buffer));
}

void SSD1306_UpdateScreen(void) {
    SSD1306_WriteCommand(0x21); // kolom address
    SSD1306_WriteCommand(0);
    SSD1306_WriteCommand(SSD1306_WIDTH - 1);

    SSD1306_WriteCommand(0x22); // halaman address
    SSD1306_WriteCommand(0);
    SSD1306_WriteCommand((SSD1306_HEIGHT / 8) - 1);

    HAL_I2C_Mem_Write(&hi2c1, SSD1306_I2C_ADDR, 0x40, 1, ssd1306_buffer, sizeof(ssd1306_buffer), 200);
}

void SSD1306_DrawPixel(uint8_t x, uint8_t y, bool color) {
    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;

    if (color) {
        ssd1306_buffer[x + (y / 8) * SSD1306_WIDTH] |= (1 << (y % 8));
    } else {
        ssd1306_buffer[x + (y / 8) * SSD1306_WIDTH] &= ~(1 << (y % 8));
    }
}

void SSD1306_DrawHLine(uint8_t x, uint8_t y, uint8_t w, bool color) {
    for (uint8_t i = 0; i < w; i++) {
        SSD1306_DrawPixel(x + i, y, color);
    }
}

void SSD1306_DrawVLine(uint8_t x, uint8_t y, uint8_t h, bool color) {
    for (uint8_t i = 0; i < h; i++) {
        SSD1306_DrawPixel(x, y + i, color);
    }
}

void SSD1306_DrawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool color) {
    SSD1306_DrawHLine(x, y, w, color);
    SSD1306_DrawHLine(x, y + h - 1, w, color);
    SSD1306_DrawVLine(x, y, h, color);
    SSD1306_DrawVLine(x + w - 1, y, h, color);
}

void SSD1306_FillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool color) {
    for (uint8_t i = 0; i < w; i++) {
        for (uint8_t j = 0; j < h; j++) {
            SSD1306_DrawPixel(x + i, y + j, color);
        }
    }
}

void SSD1306_DrawChar(uint8_t x, uint8_t y, char ch, bool color) {
    if (ch >= 'a' && ch <= 'z') {
        ch -= 32; // Konversi huruf kecil ke kapital
    }
    if (ch < 32 || ch > 90) {
        ch = ' ';
    }

    uint8_t idx = ch - 32;
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t line = font5x7[idx][i];
        for (uint8_t j = 0; j < 7; j++) {
            SSD1306_DrawPixel(x + i, y + j, (line & (1 << j)) ? color : !color);
        }
    }
}

void SSD1306_DrawString(uint8_t x, uint8_t y, const char *str, bool color) {
    while (*str) {
        SSD1306_DrawChar(x, y, *str++, color);
        x += 6; // 5 piksel huruf + 1 piksel spasi
    }
}
