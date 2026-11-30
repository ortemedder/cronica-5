// prueba_pantalla - busca el ajuste de la pantalla RGB de la ESP32-8048S050C que no parpadea.
// Sin WiFi. Toca SIGUIENTE para probar el siguiente ajuste (la placa se reinicia con el).
// Toca ANIMACION para mover una barra y cargar la memoria, como hace La Cronica.
// Mismos ajustes de placa que la Cronica (ESP32S3 Dev Module, esp32 2.0.17, OPI PSRAM, 16MB).
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include <Preferences.h>

struct Ajuste { const char *nombre; uint32_t mhz; bool neg, idle; int8_t hf, hp, hb, vf, vp, vb; uint8_t psram; };
const Ajuste AJ[] = {
  {"A 16MHz 8/4/8 (v0.1.2)",       16, 1, 0,   8,  4,  8,  8,  4,  8, 2},
  {"B 16MHz flanco contrario",     16, 0, 0,   8,  4,  8,  8,  4,  8, 2},
  {"C 12MHz 8/4/8",                12, 1, 0,   8,  4,  8,  8,  4,  8, 2},
  {"D 16MHz 8/4/43 8/4/12",        16, 1, 0,   8,  4, 43,  8,  4, 12, 2},
  {"E 16MHz 210/30/16 22/13/10",   16, 1, 0, 210, 30, 16, 22, 13, 10, 2},
  {"F 12MHz 210/30/16 22/13/10",   12, 1, 0, 210, 30, 16, 22, 13, 10, 2},
  {"G 16MHz 8/4/8 memoria mixta",  16, 1, 0,   8,  4,  8,  8,  4,  8, 1},
  {"H 14MHz 8/4/43 8/4/12",        14, 1, 0,   8,  4, 43,  8,  4, 12, 2},
};
const int NAJ = sizeof(AJ) / sizeof(AJ[0]);
int na = 0; bool anim = false;

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_RGB _panel; lgfx::Bus_RGB _bus; lgfx::Light_PWM _luz; lgfx::Touch_GT911 _tactil;
public:
  void prepara(const Ajuste &a) {
    { auto c = _panel.config(); c.memory_width = c.panel_width = 800; c.memory_height = c.panel_height = 480; _panel.config(c); }
    { auto c = _panel.config_detail(); c.use_psram = a.psram; _panel.config_detail(c); }
    { auto c = _bus.config(); c.panel = &_panel;
      c.pin_d0 = 8; c.pin_d1 = 3; c.pin_d2 = 46; c.pin_d3 = 9; c.pin_d4 = 1;
      c.pin_d5 = 5; c.pin_d6 = 6; c.pin_d7 = 7; c.pin_d8 = 15; c.pin_d9 = 16; c.pin_d10 = 4;
      c.pin_d11 = 45; c.pin_d12 = 48; c.pin_d13 = 47; c.pin_d14 = 21; c.pin_d15 = 14;
      c.pin_henable = 40; c.pin_vsync = 41; c.pin_hsync = 39; c.pin_pclk = 42;
      c.freq_write = a.mhz * 1000000;
      c.hsync_polarity = 0; c.hsync_front_porch = a.hf; c.hsync_pulse_width = a.hp; c.hsync_back_porch = a.hb;
      c.vsync_polarity = 0; c.vsync_front_porch = a.vf; c.vsync_pulse_width = a.vp; c.vsync_back_porch = a.vb;
      c.pclk_active_neg = a.neg; c.pclk_idle_high = a.idle; c.de_idle_high = 0;
      _bus.config(c); }
    _panel.setBus(&_bus);
    { auto c = _luz.config(); c.pin_bl = 2; c.freq = 44100; c.pwm_channel = 7; _luz.config(c); _panel.setLight(&_luz); }
    { auto c = _tactil.config(); c.x_min = 0; c.x_max = 799; c.y_min = 0; c.y_max = 479; c.pin_int = -1; c.pin_rst = 38;
      c.bus_shared = false; c.i2c_port = 1; c.pin_sda = 19; c.pin_scl = 20; c.freq = 400000; c.i2c_addr = 0x14;
      _tactil.config(c); _panel.setTouch(&_tactil); }
    setPanel(&_panel);
  }
};
LGFX tft;
LGFX_Sprite barra(&tft);
Preferences pref;

void boton(int x, int y, int w, const char *t, uint32_t c) {
  tft.fillRoundRect(x, y, w, 70, 10, c); tft.setTextColor(TFT_BLACK); tft.setTextDatum(middle_center);
  tft.drawString(t, x + w / 2, y + 35); tft.setTextDatum(top_left);
}
void pantalla() {
  tft.fillScreen(0x0d0904u);
  const uint32_t col[] = {0xff0000u, 0x00ff00u, 0x0000ffu, 0xffffffu, 0xff8c00u, 0xffd228u, 0x5aaaffu, 0x000000u};
  for (int i = 0; i < 8; i++) tft.fillRect(i * 100, 0, 100, 120, col[i]);
  for (int x = 0; x < 800; x++) tft.drawFastVLine(x, 120, 40, tft.color888(x * 255 / 799, x * 255 / 799, x * 255 / 799));
  tft.setFont(&fonts::FreeSansBold18pt7b); tft.setTextColor(0xffd228u);
  tft.drawString(String("Ajuste ") + AJ[na].nombre, 20, 180);
  tft.setFont(&fonts::FreeSans12pt7b); tft.setTextColor(0xf2e6d6u);
  tft.drawString(String(na + 1) + " de " + NAJ + "   ·   animacion: " + (anim ? "SI" : "no"), 20, 230);
  tft.drawString("Si parpadea o tiembla, toca SIGUIENTE.", 20, 265);
  tft.setFont(&fonts::FreeSansBold18pt7b);
  boton(20, 390, 360, "SIGUIENTE", 0x5adc78u);
  boton(420, 390, 360, anim ? "PARAR ANIMACION" : "ANIMACION", 0x5aaaffu);
}

void setup() {
  Serial.begin(115200);
  pref.begin("prueba", false); na = pref.getInt("aj", 0) % NAJ; anim = pref.getBool("anim", false);
  Serial.printf("\nprueba_pantalla: ajuste %s, animacion %d\n", AJ[na].nombre, anim);
  tft.prepara(AJ[na]); tft.init(); tft.setBrightness(200);
  barra.setPsram(true); barra.setColorDepth(16); barra.createSprite(800, 60);
  pantalla();
}

void loop() {
  static uint32_t tAnim = 0; static int bx = 0;
  int32_t x, y;
  if (tft.getTouch(&x, &y) && y > 380) {
    if (x < 400) { pref.putInt("aj", (na + 1) % NAJ); }
    else pref.putBool("anim", !anim);
    while (tft.getTouch(&x, &y)) delay(20);
    delay(100); ESP.restart();
  }
  if (anim && millis() - tAnim >= 33) {   // como el teletipo: repinta una franja 30 veces por segundo
    tAnim = millis(); bx = (bx + 6) % 800;
    barra.fillScreen(0x0b0700u); barra.fillRect(bx, 10, 120, 40, 0xff8c00u);
    barra.setFont(&fonts::FreeSans12pt7b); barra.setTextColor(0xffcf8au); barra.drawString("Swoilz HE-D c1-13: nueva obra", 800 - bx, 18);
    barra.pushSprite(0, 310);
  }
  delay(1);
}
