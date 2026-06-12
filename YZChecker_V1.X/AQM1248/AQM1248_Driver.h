// AQM1248 128x64 LCD Driver
// (c) 2022 Eleken

#pragma once
// Declare (SPI Function)
void AQM1248_WriteData(const uint8_t* buf, uint16_t length);
void AQM1248_WriteCommand(uint8_t cmd);

// Init
void AQM1248_Init();
void AQM1248_Shutdown();

// 0-63
void AQM1248_SetContrast(uint8_t newContrast);
// x: row(0-127)
// y: column(0-5)
void AQM1248_SetPos(uint8_t x, uint8_t y);

void AQM1248_ClearLine(uint8_t y);
void AQM1248_Clear();

// Draw bitmap from current pos
// bmp[0]: the most left row. b0: top - b7: bottom
// bmp[7]: the most right row.
void AQM1248_Draw8x8(const uint8_t* bmp);

// x: row(0-127), y:column(0-7)
void AQM1248_DrawText(const char* text, uint8_t x, uint8_t y);

// Show numbers with 12x24 pixel
void AQM1248_ShowNumber(uint16_t value, uint8_t digits, uint8_t x, uint8_t y, uint8_t dpPos);

// x: row(0-127), y:column(0-7)
void AQM1248_ShowCharacterIcon(char* c, uint8_t length, uint8_t x, uint8_t y);

