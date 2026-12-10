// pantalla.h - placa ESP32-8048S050C: pantalla RGB 800x480 (ST7262), tactil GT911 y luz en GPIO 2.
// v0.2: la pantalla va con Arduino_GFX (con LovyanGFX temblaba). LovyanGFX se queda para dibujar en sprites
// (fuentes con acentos, figuras) y vuelca() copia el sprite a la imagen de la pantalla.
#pragma once
#include <Arduino_GFX_Library.h>   // "GFX Library for Arduino" 1.4.9 (las nuevas piden la esp32 3.x)
#include <esp32s3/rom/cache.h>
#include <Wire.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

Arduino_ESP32RGBPanel *rgb = new Arduino_ESP32RGBPanel(
  40 /* DE */, 41 /* VSYNC */, 39 /* HSYNC */, 42 /* PCLK */,
  45, 48, 47, 21, 14 /* R0-R4 */, 5, 6, 7, 15, 16, 4 /* G0-G5 */, 8, 3, 46, 9, 1 /* B0-B4 */,
  0, 8, 4, 8 /* hsync */, 0, 8, 4, 8 /* vsync */, 1 /* pclk_active_neg */, PANTALLA_MHZ * 1000000UL /* config.h */);
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(800, 480, rgb, 0, false /* sin auto_flush: lo hace vuelca() */);
uint16_t *fb = nullptr;   // imagen de la pantalla (PSRAM)

LGFX_Sprite tft;   // no se ve: solo sirve para medir textos con las fuentes

// Los sprites van en rgb565_nonswapped (el mismo formato que la imagen de la pantalla) y se copian tal cual
void vuelca(LGFX_Sprite &s, int x, int y) {
  if (!fb) return;
  int w = s.width(), h = s.height();
  const uint16_t *src = (const uint16_t *)s.getBuffer();
  if (x == 0 && w == 800) memcpy(fb + y * 800, src, w * h * 2);
  else for (int r = 0; r < h; r++) memcpy(fb + (y + r) * 800 + x, src + r * w, w * 2);
  Cache_WriteBack_Addr((uint32_t)(fb + y * 800), h * 800 * 2);
}
// v0.4 (espejo): copia de un sprite de pantalla entera solo las franjas de 8 filas que cambian. Devuelve cuantas.
int copiaCambios(LGFX_Sprite &s, bool todo) {
  if (!fb || s.width() != 800 || s.height() != 480) return 0;
  const uint16_t *src = (const uint16_t *)s.getBuffer(); int n = 0;
  for (int y = 0; y < 480; y += 8) {
    size_t b = 8 * 800 * 2;
    if (!todo && !memcmp(fb + y * 800, src + y * 800, b)) continue;
    memcpy(fb + y * 800, src + y * 800, b);
    Cache_WriteBack_Addr((uint32_t)(fb + y * 800), b); n++;
  }
  return n;
}
void pantallaRellena(uint32_t rgb888) {
  gfx->fillScreen(gfx->color565((rgb888 >> 16) & 255, (rgb888 >> 8) & 255, rgb888 & 255));
  Cache_WriteBack_Addr((uint32_t)fb, 800 * 480 * 2);
}
void luz(uint8_t brillo) { pinMode(2, OUTPUT); digitalWrite(2, brillo ? HIGH : LOW); }   // v0.2.1: a tope (con PWM salia oscura)

// ---------- tactil GT911 (I2C en 19/20, reset en 38) ----------
uint8_t gtDir = 0; uint16_t gtW = 800, gtH = 480;
bool gtLee(uint16_t reg, uint8_t *b, int n) {
  Wire.beginTransmission(gtDir); Wire.write(reg >> 8); Wire.write(reg & 255);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((int)gtDir, n) != n) return false;
  for (int i = 0; i < n; i++) b[i] = Wire.read();
  return true;
}
void gtEscribe(uint16_t reg, uint8_t v) {
  Wire.beginTransmission(gtDir); Wire.write(reg >> 8); Wire.write(reg & 255); Wire.write(v); Wire.endTransmission();
}
void tactilInicia() {
  pinMode(38, OUTPUT); digitalWrite(38, LOW); delay(10); digitalWrite(38, HIGH); delay(60);
  Wire.begin(19, 20, 400000);
  for (uint8_t d : {0x5D, 0x14}) { Wire.beginTransmission(d); if (Wire.endTransmission() == 0) { gtDir = d; break; } }
  uint8_t c[4];
  if (gtDir && gtLee(0x8048, c, 4)) {   // resolucion que tiene configurada el GT911
    uint16_t w = c[0] | (c[1] << 8), h = c[2] | (c[3] << 8);
    if (w > 100 && h > 100) { gtW = w; gtH = h; }
  }
  Serial.printf("GT911 en 0x%02X, %ux%u\n", gtDir, gtW, gtH);
}
// Devuelve true si hay un dedo (y su posicion). Lee como mucho cada 15 ms.
bool tactil(int32_t *x, int32_t *y) {
  static uint32_t t = 0; static bool hay = false; static int32_t ux, uy;
  if (gtDir && millis() - t >= 15) {
    t = millis();
    uint8_t st;
    if (gtLee(0x814E, &st, 1) && (st & 0x80)) {
      uint8_t p[4];
      if ((st & 0x0F) && gtLee(0x8150, p, 4)) {
        ux = (int32_t)(p[0] | (p[1] << 8)) * 800 / gtW; uy = (int32_t)(p[2] | (p[3] << 8)) * 480 / gtH;
        hay = true;
      } else hay = false;
      gtEscribe(0x814E, 0);
    }
  }
  *x = ux; *y = uy; return hay;
}

bool pantallaInicia() {
  if (!gfx->begin()) { Serial.println("ERROR: gfx->begin()"); return false; }
  fb = gfx->getFramebuffer();
  tft.setColorDepth(16); tft.createSprite(1, 1);
  tactilInicia();
  return fb != nullptr;
}
