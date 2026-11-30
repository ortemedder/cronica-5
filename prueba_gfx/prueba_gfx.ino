// prueba_gfx - la misma prueba de colores pero con la libreria Arduino_GFX (la que suelen usar las demos de fabrica).
// Sin tactil ni WiFi. Los primeros 10 s, imagen quieta; despues, una barra en movimiento.
// Libreria: "GFX Library for Arduino" (moononournation) version 1.4.9. Placa igual que la Cronica.
#include <Arduino_GFX_Library.h>

Arduino_ESP32RGBPanel *bus = new Arduino_ESP32RGBPanel(
  40 /* DE */, 41 /* VSYNC */, 39 /* HSYNC */, 42 /* PCLK */,
  45, 48, 47, 21, 14 /* R0-R4 */, 5, 6, 7, 15, 16, 4 /* G0-G5 */, 8, 3, 46, 9, 1 /* B0-B4 */,
  0, 8, 4, 8 /* hsync */, 0, 8, 4, 8 /* vsync */, 1 /* pclk_active_neg */, 16000000 /* 16 MHz */);
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(800, 480, bus);

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT); digitalWrite(2, HIGH);   // luz
  if (!gfx->begin()) Serial.println("gfx->begin() fallo");
  gfx->fillScreen(0x0841);
  const uint16_t col[] = {RED, GREEN, BLUE, WHITE, 0xFC60, 0xFE85, 0x5D5F, BLACK};
  for (int i = 0; i < 8; i++) gfx->fillRect(i * 100, 0, 100, 120, col[i]);
  for (int x = 0; x < 800; x++) { uint8_t v = x * 255 / 799; gfx->drawFastVLine(x, 120, 40, gfx->color565(v, v, v)); }
  gfx->setTextColor(0xFE85); gfx->setTextSize(3);
  gfx->setCursor(20, 190); gfx->print("PRUEBA CON ARDUINO_GFX");
  gfx->setTextColor(WHITE); gfx->setTextSize(2);
  gfx->setCursor(20, 240); gfx->print("10 s quieta y luego barra en movimiento");
}

void loop() {
  static int bx = 0; static uint32_t t = 0;
  if (millis() < 10000 || millis() - t < 33) return;
  t = millis();
  gfx->fillRect(0, 310, 800, 60, 0x0820);
  bx = (bx + 6) % 800; gfx->fillRect(bx, 320, 120, 40, 0xFC60);
  gfx->setTextColor(0xFE71); gfx->setTextSize(2); gfx->setCursor(800 - bx, 332); gfx->print("Swoilz HE-D c1-13: nueva obra");
}
