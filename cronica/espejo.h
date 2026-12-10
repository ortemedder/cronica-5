// espejo.h - ESPEJO: la ventana del lanzador del autosalto (PC) en la pantalla.
// El PC manda una foto JPEG (800x480 como mucho) cada segundo por TCP al puerto PUERTO_ESPEJO: "ESP1" + largo (4 bytes,
// little endian) + JPEG. La tarea de red la deja en la PSRAM; loop la descomprime en un sprite y copia a la pantalla
// solo las franjas que cambian (copiar la pantalla entera la hace parpadear).
// Para encontrar la placa sin saber su IP, el PC manda por difusion "AS? " al puerto del registro y la placa contesta "CR5 ".
// Mientras lleguen fotos se ve el espejo; ESPEJO_MS sin fotos: vuelve a lo de antes. Tocar: La Cronica durante QUITA_MS.
#pragma once

const uint16_t PUERTO_ESPEJO = 47807;
const uint32_t ESPEJO_MS = 10 * 1000UL;          // sin fotos 10 s: deja el espejo
const uint32_t QUITA_MS = 2 * 60 * 1000UL;       // tras tocar, 2 min sin espejo
const size_t ESPEJO_MAX = 300 * 1024;            // foto mas grande que se acepta

LGFX_Sprite espejoS(&tft);                        // la foto descomprimida (800 x 480, en la PSRAM)
volatile uint8_t *espejoJpg = nullptr;           // foto recibida (la suelta loop)
volatile size_t espejoLen = 0;
volatile bool hayEspejo = false;                 // la tarea de red dejo una foto
bool verEspejo = false, espejoListo = false;
uint32_t tUltEspejo = 0, tQuitaEspejo = 0;
uint32_t nEspejo = 0, nFranjas = 0;              // fotos y franjas copiadas (para el Monitor Serie)

bool preparaEspejo() {
  if (espejoListo) return true;
  espejoS.setPsram(true); espejoS.setColorDepth(PROF_SPRITE);
  espejoListo = espejoS.createSprite(ANCHO, ALTO);
  if (!espejoListo) Serial.println("ESPEJO: sin memoria para la imagen");
  return espejoListo;
}

// Pone la foto en la pantalla: devuelve las franjas copiadas
int pintaEspejo(const uint8_t *jpg, size_t len, bool todo) {
  if (!preparaEspejo()) return 0;
  espejoS.fillScreen((uint32_t)0x000000);
  if (!espejoS.drawJpg(jpg, len, 0, 0, ANCHO, ALTO)) { Serial.println("ESPEJO: JPEG no valido"); return 0; }
  return copiaCambios(espejoS, todo);
}
