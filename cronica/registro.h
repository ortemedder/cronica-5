// registro.h - el registro del autosalto (script del PC de juego) en la pantalla.
// El PC manda cada linea por WiFi (UDP a toda la red local, puerto PUERTO_REG) con el prefijo "AS1 ".
// Al llegar lineas, la pantalla cambia sola a la del registro; tras REG_MS sin lineas vuelve a La Cronica.
// Tocar la pantalla del registro: vuelve a La Cronica. Tocar la cabecera de La Cronica (arriba del todo): ver el registro.
// La escucha UDP esta en red.h (tareaUdp); aqui solo los datos y el dibujo (asi el simulador lo puede pintar).
#pragma once

const uint16_t PUERTO_REG = 47805;               // el mismo que PUERTO_PANTALLA5 en autosalto.py
const uint32_t REG_MS = 3 * 60 * 1000UL;         // sin lineas 3 min: vuelve a La Cronica
const int REG_N = 120, REG_LEN = 200;            // lineas que se guardan y largo maximo

char regLin[REG_N][REG_LEN];                      // anillo de lineas (las da loop, nunca la tarea de red)
int regIni = 0, regCuenta = 0;
bool verRegistro = false, hayReg = false, regRepinta = false;
uint32_t tUltReg = 0, tRegAct = 0;                // ultima linea / ultima vez que se pidio ver el registro
String regVersion, regSalto, regBrujula, regComb;

// ---------- quita lo que no tiene la fuente ----------
String limpiaReg(const char *t) {
  String s; const char *p = t;
  while (*p) {
    uint32_t cp = sigCP(p);
    if (cp == '\t') cp = ' ';
    if (cp < 0x20) continue;
    if (!tieneGlifo(cp)) { cp = traduceEmoji(cp); if (!cp) cp = '?'; }
    ponCP(s, cp);
  }
  s.trim();
  return s;
}
const char *msgReg(const char *l) {   // el texto sin la hora "HH:MM:SS "
  return (strlen(l) > 9 && l[2] == ':' && l[5] == ':' && l[8] == ' ') ? l + 9 : l;
}

// Una linea nueva (desde loop). Las de la brujula y la reticula, que salen sin parar, van solo a la banda de arriba.
void anadeLineaReg(const char *linea) {
  uint32_t ms = millis();
  if (!hayReg || ms - tUltReg > REG_MS) verRegistro = true;   // empieza una tanda: se ensena sola
  hayReg = true; tUltReg = ms; tRegAct = ms;
  String s = limpiaReg(linea); if (!s.length()) return;
  const char *m = msgReg(s.c_str());
  regRepinta = true;
  if (!strncmp(m, "brujula", 7) || !strncmp(m, "reticula", 8)) { regBrujula = m; return; }
  if (!strncmp(m, "Autosalto Elite", 15)) { regVersion = m + 16; regSalto = ""; regBrujula = ""; }
  if (!strncmp(m, "Salto ", 6)) regSalto = m;
  if (!strncmp(m, "Combustible al", 14)) { String c = m; int i = c.indexOf('%'); regComb = i > 0 ? c.substring(0, i + 1) : c; }
  int i = (regIni + regCuenta) % REG_N;
  if (regCuenta == REG_N) regIni = (regIni + 1) % REG_N; else regCuenta++;
  strncpy(regLin[i], s.c_str(), REG_LEN - 1); regLin[i][REG_LEN - 1] = 0;
}

// color de cada linea segun lo que dice
uint32_t colorReg(const char *m) {
  auto tiene = [&](const char *k) { return strstr(m, k) != nullptr; };
  if (tiene("Paro") || tiene("No ") || tiene("SOBRECALENTAMIENTO") || tiene("Error") || tiene("error") || tiene("sin tecla")
      || tiene("SIN TECLA") || tiene("Masa bloqueada") || tiene("colgado") || tiene("Huyo") || tiene("deslumbrada")) return C_ROJO;
  if (!strncmp(m, "Salto ", 6) || tiene("Llegada") || tiene("Saltando") || !strncmp(m, "Fin:", 4) || tiene("listo") || tiene("hecho")) return C_VERDE;
  if (tiene("Turbo") || tiene("turbo") || tiene("Combustible") || tiene("Repost") || tiene("PROCESO") || tiene("Recog") || tiene("combustible")) return C_AMARILLO;
  if (tiene("FSD")) return C_CIAN;
  return C_TEXTO2;
}

// parte un texto en trozos que caben en w px (por espacios si se puede)
std::vector<String> parteReg(LovyanGFX &g, const String &s, int w) {
  std::vector<String> r; String cur; int ultEsp = -1;
  const char *p = s.c_str();
  while (*p) {
    const char *q = p; uint32_t cp = sigCP(q);
    String ch = String(p).substring(0, q - p); p = q;
    if (g.textWidth(cur + ch) > w && cur.length()) {
      if (cp != ' ' && ultEsp > 0) { r.push_back(cur.substring(0, ultEsp)); cur = cur.substring(ultEsp + 1); }
      else { r.push_back(cur); cur = ""; }
      ultEsp = -1;
      if (cp == ' ') continue;
    }
    if (cp == ' ') ultEsp = cur.length();
    cur += ch;
  }
  if (cur.length()) r.push_back(cur);
  return r;
}

// ---------- las lineas, de abajo (la mas nueva) hacia arriba ----------
void pintaRegistro() {
  LGFX_Sprite &g = lienzo;
  g.fillScreen(C_FONDO);
  for (int y = 3; y < CON_H; y += 4) g.drawFastHLine(0, y, ANCHO, (uint32_t)0x110c06);   // lineas de monitor
  g.setFont(&FU[MONO].f);
  const int alto = FU[MONO].alto + 4, xh = MARGEN, wh = g.textWidth("00:00:00 "), xt = xh + wh, w = ANCHO - MARGEN - xt;
  int y = CON_H - 8;
  if (!regCuenta) {
    const char *t = "Esperando al autosalto del PC…";
    g.setTextColor(C_NAR_OSC); g.drawString(t, (ANCHO - g.textWidth(t)) / 2, CON_H / 2 - 10);
  }
  for (int k = regCuenta - 1; k >= 0 && y > 0; k--) {
    const char *l = regLin[(regIni + k) % REG_N], *m = msgReg(l);
    std::vector<String> tr = parteReg(g, m, w);
    uint32_t c = colorReg(m);
    if (k < regCuenta - 1) c = mezcla(C_FONDO, c, max(0.45f, 1.0f - 0.03f * (regCuenta - 1 - k)));   // las viejas, mas apagadas
    for (int j = (int)tr.size() - 1; j >= 0 && y > 0; j--) {
      y -= alto;
      g.setTextColor(c); g.drawString(tr[j], xt, y);
    }
    if (m != l) { g.setTextColor(C_NAR_OSC); g.drawString(String(l).substring(0, 8), xh, y); }
  }
  g.pushSprite(0, CON_Y);
}

// ---------- cabecera: titulo, salto en curso, estado y banda con la brujula ----------
void pintaCabReg() {
  LGFX_Sprite &g = cabS;
  for (int y = 0; y < CAB_H; y++) g.drawFastHLine(0, y, ANCHO, mezcla((uint32_t)0x02101a, C_FONDO, y / (float)CAB_H));
  g.setFont(&FU[CABF].f); g.setTextColor((uint32_t)C_CREMA);
  g.drawString("AUTOSALTO", MARGEN, 4);
  int xv = MARGEN + g.textWidth("AUTOSALTO") + 12;
  g.setFont(&FU[MONO].f); g.setTextColor((uint32_t)C_CIAN);
  g.drawString(regVersion.length() ? regVersion : String("Elite Dangerous"), xv, 22);
  uint32_t seg = (millis() - tUltReg) / 1000;
  String est = !hayReg ? String("sin datos del PC") : seg < 20 ? String("● en marcha") : "última línea hace " + (seg < 120 ? String(seg) + " s" : String(seg / 60) + " min");
  g.setTextColor((uint32_t)(seg < 20 && hayReg ? C_VERDE : C_NAR_CLA));
  g.drawString(est, ANCHO - MARGEN - g.textWidth(est), 10);
  if (regComb.length()) { g.setTextColor((uint32_t)C_AMARILLO); g.drawString(regComb, ANCHO - MARGEN - g.textWidth(regComb), 30); }
  g.setFont(&FU[TXTB].f); g.setTextColor((uint32_t)C_VERDE);
  String sa = regSalto.length() ? regSalto : String("—");
  while (sa.length() > 4 && g.textWidth(sa) > ANCHO - 2 * MARGEN - 200) sa = sa.substring(0, sa.length() - 4) + "…";
  g.drawString(sa, MARGEN, 40);
  // banda HUD (azul) con la ultima lectura de la brujula
  const int y0 = 62, h = 18, x0 = 10, x1 = ANCHO - 10;
  for (int x = x0; x < x1; x++) {
    float t = fabsf((x - ANCHO / 2.0f) / ((x1 - x0) / 2.0f));
    int borde = min(x - x0, x1 - 1 - x); int hh = borde < 10 ? h * borde / 10 : h;
    g.drawFastVLine(x, y0 + (h - hh) / 2, max(1, hh), mezcla((uint32_t)0x9fdcff, C_AZUL, t));
  }
  g.setFont(&FU[MONOB].f); g.setTextColor((uint32_t)0x001424);
  String b = regBrujula.length() ? regBrujula : String("brújula: sin lectura");
  g.drawString(b, (ANCHO - g.textWidth(b)) / 2, y0 + 3);
  g.pushSprite(0, 0);
}

void pintaTeleReg() {
  LGFX_Sprite &g = teleS;
  g.fillScreen((uint32_t)0x00070b);
  uint32_t borde = mezcla((uint32_t)0x00070b, C_AZUL, 0.4f);
  g.drawFastHLine(0, 0, ANCHO, borde); g.drawFastHLine(0, TEL_H - 1, ANCHO, borde);
  g.setFont(&FU[MONO].f); g.setTextColor(mezcla((uint32_t)0x00070b, C_CIAN, 0.7f));
  const char *t = "REGISTRO DEL AUTOSALTO · toca la pantalla para volver a La Crónica";
  g.drawString(t, (ANCHO - g.textWidth(t)) / 2, 5);
  g.pushSprite(0, TEL_Y);
}
