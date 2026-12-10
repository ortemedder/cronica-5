# cronica-5 · La Crónica de Sion en la pantalla de 5"

> **IMPORTANTE:** paquete de placas **esp32 2.0.17** (NO la 3.x), como en radar-cdsn. Si el IDE ofrece actualizar el paquete esp32, decir que no.

La pestaña **Crónica** de la web cdsn-web, en la placa **ESP32-8048S050C** (ESP32-S3 N16R8, 800×480, táctil GT911):
banda HUD, teletipo, ÚLTIMA HORA, informe de inteligencia (parte del día), últimas noticias por secciones,
reportaje (noticia fija) y hemeroteca. Fondo oscuro, bordes dorados y alertas en rojo. Se desplaza con el dedo.

Lee de GitHub `ortemedder/cdsn-datos` cada 5 min: `faccion.json` (noticias, fija, hemeroteca), `noticia_fija.txt` y `cronica_ia.json`.
Guarda una copia en la placa, así que al encender sin WiFi enseña lo último que bajó.

## Arduino IDE
- Placa: **ESP32S3 Dev Module** (paquete esp32 **2.0.17**).
- **PSRAM: OPI PSRAM** · **Flash Size: 16MB** · **Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS)**.
- Librerías (Gestor de librerías): **GFX Library for Arduino** (moononournation) **1.4.9** (no más nueva), **LovyanGFX** (lovyan03, 1.2.x) y **ArduinoJson** (Benoit Blanchon, versión 7).
- Copia `cronica/mi_wifi.h.ejemplo` como `cronica/mi_wifi.h` y pon tu WiFi (2,4 GHz). `mi_wifi.h` no se sube a GitHub.
- Abre `cronica/cronica.ino` y súbelo. En el Monitor Serie (115200) sale cómo va la descarga.

## Manejo
- Arrastrar arriba/abajo: desplazar (con inercia). Tocar la cabecera: volver arriba.
- Botones de sección: Todas, Almirante, Conflictos, Expansión, Vecindario… («Todas» = lo nuestro; lo de otras facciones, en Vecindario).
- Tocar una noticia con «▸ ver resumen», un comunicado de la hemeroteca o «Partes anteriores»: se abre o se cierra.
- Sin tocar 5 min, vuelve arriba sola.

## Registro del autosalto (v0.3)
El script `autosalto.py` (repo autosalto-elite, v0.28 o más) manda cada línea de su registro por WiFi (UDP, puerto 47805, a toda la red local).
Mientras llegan líneas, la placa cambia sola a la pantalla **AUTOSALTO**: salto en curso, combustible, última lectura de la brújula y el registro en colores
(rojo = problemas, verde = saltos, amarillo = combustible y turbo). A los 3 min sin líneas vuelve a La Crónica.
- Tocar la pantalla del registro: volver a La Crónica. Tocar la cabecera de La Crónica (arriba del todo): ver el registro.
- El PC y la placa tienen que estar en la misma red. Si el registro no llega (algunos routers no pasan la difusión por WiFi), pon en `IP_PANTALLA5` de autosalto.py la IP de la placa: sale en el Monitor Serie («escuchando UDP 47805 en 192.168.…»).

## Espejo del lanzador (v0.4)
El lanzador del autosalto (v1.20 o más, casilla «Pantalla de 5": espejo de la ventana») manda cada segundo una foto JPEG
de su parte de abajo (brújula, datos, gráficas, mira) a la placa por TCP, puerto 47807. La placa la enseña a pantalla
completa y solo copia las franjas que cambian, para que no parpadee. Si la IP de la pantalla es 255.255.255.255, el PC
busca la placa solo (pregunta «AS? » por difusión al puerto 47805 y la placa contesta «CR5 »).
- Mientras lleguen fotos se ve el espejo; 10 s sin fotos, vuelve a lo de antes (registro o La Crónica).
- Tocar el espejo: La Crónica durante 2 min.
- En el Monitor Serie: «ESPEJO: esperando fotos en TCP 47807» y, cada 60 fotos, cuántas franjas se copian.

## Archivos
- `cronica/cronica.ino`: arranque, táctil y bucle. `config.h`: versión, direcciones, tiempos y colores.
- `pantalla.h`: pantalla con Arduino_GFX, táctil GT911 (19/20, reset 38) y luz (GPIO 2). Se dibuja con LovyanGFX en sprites y se copia a la pantalla.
- `modelo.h`: los datos en la PSRAM. `red.h`: WiFi, descarga (en el núcleo 0), copia en FFat, hora y escucha UDP del autosalto.
- `registro.h`: la pantalla del registro del autosalto. `espejo.h`: el espejo del lanzador.
- `maqueta.h`: monta La Crónica (igual que la web). `dibujo.h`: cabecera, teletipo, dibujos y la ventana que se ve.
- `fuentes.h` y `emblema.h`: generados por `herramientas/` (fuentes DejaVu con acentos; emblema de CDSN de cdsn-web).
- `herramientas/simulador/`: compila La Crónica en el PC y saca capturas con los datos de una copia de cdsn-datos.

Capturas del simulador: `imagenes/` (`registro.png` = pantalla del autosalto).

## Pendiente (fase 2)
- Botón **🔊 Escuchar parte**: un MP3 que genera la Orange Pi del pueblo y suena en el altavoz de la placa.
- Las imágenes con datos de la web (marcador de la guerra, influencia de 7 días) necesitan `sistemas` de faccion.json: de momento no salen.

## Versiones
- v0.4 (10/12/2026): ESPEJO: la ventana del lanzador del autosalto (v1.20 o más) en la pantalla, una foto por segundo por WiFi (TCP 47807); solo se copian las franjas que cambian.
- v0.3.2 (05/12/2026): teletipo quieto por defecto (moverlo hacía parpadear la pantalla); el registro del autosalto se repinta como mucho 2 veces por segundo.
- v0.3.1 (05/12/2026): pantalla otra vez a 16 MHz (a 14 sale en blanco).
- v0.3 (05/12/2026): pantalla del registro del autosalto por WiFi (UDP 47805), sobre la v0.2.1. Reloj de la pantalla en config.h (PANTALLA_MHZ) para probar contra el parpadeo. Compila con esp32 2.0.17 y Arduino_GFX 1.4.9; probada en el simulador.
- v0.2.1 (30/11/2026): luz a tope; prueba_gfx v2.
- v0.2 (30/11/2026): la pantalla pasa a Arduino_GFX (con LovyanGFX temblaba en todos los ajustes); táctil GT911 leído directamente.
- v0.1.2 (27/11/2026): contra el parpadeo: imagen entera en la PSRAM y 20 imágenes por segundo (TELETIPO 0 en config.h para dejarlo quieto).
- v0.1.1 (27/11/2026): arreglada la pantalla en blanco (reloj de la pantalla).
- v0.1 (27/11/2026): primera versión (probada en el simulador; falta probarla en la placa).

Creado por Cmdr Ortem Ed Der (ortemedder@gmail.com) y Claude.
