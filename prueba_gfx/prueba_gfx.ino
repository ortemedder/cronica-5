// prueba_gfx v2 - busca la velocidad de la pantalla que no tiembla con la memoria trabajando (como la Cronica).
// Siempre hay una franja moviendose (como el teletipo). Toca SIGUIENTE para otra velocidad (se reinicia).
// Toca CARGA FUERTE para copiar media pantalla 20 veces por segundo (como al desplazar).
// Libreria: "GFX Library for Arduino" 1.4.9. Placa igual que la Cronica.
#include <Arduino_GFX_Library.h>
#include <esp32s3/rom/cache.h>
#include <Wire.h>
#include <Preferences.h>

const uint32_t VEL[] = {16, 14, 12, 10, 8};
const int NV = sizeof(VEL) / sizeof(VEL[0]);
int nv = 0; bool fuerte = false;
Preferences pref;
Arduino_ESP32RGBPanel *rgb; Arduino_RGB_Display *gfx; uint16_t *fb; uint16_t *franja, *bloque;

uint8_t gt = 0;
bool toca(int &x, int &y) {   // GT911 minimo
  static uint32_t t = 0; static bool hay = false; static int ux, uy;
  if (gt && millis() - t > 20) {
    t = millis(); uint8_t st = 0, p[4];
    Wire.beginTransmission(gt); Wire.write(0x81); Wire.write(0x4E); Wire.endTransmission(); Wire.requestFrom((int)gt, 1); st = Wire.read();
    if (st & 0x80) {
      hay = false;
      if (st & 0x0F) { Wire.beginTransmission(gt); Wire.write(0x81); Wire.write(0x50); Wire.endTransmission(); Wire.requestFrom((int)gt, 4);
        for (int i = 0; i < 4; i++) p[i] = Wire.read(); ux = p[0] | (p[1] << 8); uy = p[2] | (p[3] << 8); hay = true; }
      Wire.beginTransmission(gt); Wire.write(0x81); Wire.write(0x4E); Wire.write(0); Wire.endTransmission();
    }
  }
  x = ux; y = uy; return hay;
}
void boton(int x, int y, int w, const char *t, uint16_t c) {
  gfx->fillRoundRect(x, y, w, 70, 10, c); gfx->setTextColor(BLACK); gfx->setTextSize(3);
  gfx->setCursor(x + 20, y + 24); gfx->print(t);
}

void setup() {
  Serial.begin(115200);
  pref.begin("pgfx", false); nv = pref.getInt("v", 0) % NV; fuerte = pref.getBool("f", false);
  rgb = new Arduino_ESP32RGBPanel(40, 41, 39, 42, 45, 48, 47, 21, 14, 5, 6, 7, 15, 16, 4, 8, 3, 46, 9, 1,
                                  0, 8, 4, 8, 0, 8, 4, 8, 1, VEL[nv] * 1000000);
  gfx = new Arduino_RGB_Display(800, 480, rgb);
  gfx->begin(); fb = gfx->getFramebuffer();
  pinMode(2, OUTPUT); digitalWrite(2, HIGH);
  pinMode(38, OUTPUT); digitalWrite(38, LOW); delay(10); digitalWrite(38, HIGH); delay(60);
  Wire.begin(19, 20, 400000);
  for (uint8_t d : {0x5D, 0x14}) { Wire.beginTransmission(d); if (Wire.endTransmission() == 0) { gt = d; break; } }
  Serial.printf("\nprueba_gfx v2: %u MHz, carga fuerte %d, GT911 0x%02X\n", VEL[nv], fuerte, gt);
  franja = (uint16_t *)ps_malloc(800 * 24 * 2); bloque = (uint16_t *)ps_malloc(800 * 200 * 2);
  gfx->fillScreen(0x0841);
  const uint16_t col[] = {RED, GREEN, BLUE, WHITE, 0xFC60, 0xFE85, 0x5D5F, BLACK};
  for (int i = 0; i < 8; i++) gfx->fillRect(i * 100, 0, 100, 100, col[i]);
  gfx->setTextColor(0xFE85); gfx->setTextSize(4); gfx->setCursor(20, 120);
  gfx->printf("VELOCIDAD %u MHz  (%d de %d)", VEL[nv], nv + 1, NV);
  gfx->setTextColor(WHITE); gfx->setTextSize(2); gfx->setCursor(20, 170);
  gfx->printf("carga fuerte: %s   ·   tactil: %s", fuerte ? "SI" : "no", gt ? "si" : "NO");
  boton(20, 395, 360, "SIGUIENTE", 0x5DCF);
  boton(420, 395, 360, fuerte ? "CARGA SUAVE" : "CARGA FUERTE", 0x5D5F);
}

void loop() {
  static uint32_t t = 0; static int k = 0;
  int x, y;
  if (toca(x, y) && y > 380) {
    if (x < 400) pref.putInt("v", (nv + 1) % NV); else pref.putBool("f", !fuerte);
    delay(300); ESP.restart();
  }
  if (millis() - t < 50) return;   // 20 veces por segundo, como la Cronica
  t = millis(); k += 6;
  for (int yy = 0; yy < 24; yy++) for (int xx = 0; xx < 800; xx++)   // franja tipo teletipo
    franja[yy * 800 + xx] = ((xx + k) % 160 < 120 && yy > 4 && yy < 20) ? 0xFC60 : 0x0820;
  memcpy(fb + 210 * 800, franja, 800 * 24 * 2); Cache_WriteBack_Addr((uint32_t)(fb + 210 * 800), 800 * 24 * 2);
  if (fuerte) {   // como al desplazar las noticias
    for (int i = 0; i < 800 * 150; i++) bloque[i] = ((i / 800 + k) % 40 < 20) ? 0x3186 : 0x0841;
    memcpy(fb + 240 * 800, bloque, 800 * 150 * 2); Cache_WriteBack_Addr((uint32_t)(fb + 240 * 800), 800 * 150 * 2);
  }
}
