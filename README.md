# Maqueta de estadio de futbol (ESP32 + Wokwi)

Proof of concept de los componentes, simulado en Wokwi desde VS Code.

| Componente | Pines | Que hace |
|---|---|---|
| OLED SSD1306 (0x3C) | SDA 19, SCL 18 | Rota cada 3 s: cancha 4-3-3 vs 4-4-2, jugador destacado, 3 anuncios. En gol muestra "GOOOL!" |
| LCD 16x2 I2C (0x27) | SDA 19, SCL 18 | Marcador, minuto, lugares libres, estado de luces |
| LDR + 2 LED blancos | AO 36 (VP), LEDs 25 | Luces automaticas con histeresis (prenden < 50 lux, apagan > 120 lux) y fade; parpadean en gol |
| Buzzer | 26 | Melodia de inicio, de gol, de estacionamiento lleno y silbato final |
| 4 Hall (A3144) -> 74HC165 + 4 LED bicolor | 74HC165: Q7 5, CP 17, PL 16; bicolor R/G: 32/33, 12/13, 4/0, 2/15 | Los Hall entran por el registro de desplazamiento (el CD74HC4067 de la imagen de referencia no existe en Wokwi). Bicolor: rojo ocupado, verde libre |
| 2 botones | GPIO 27 (gol local), GPIO 14 (gol visita) | Suman gol. Tras el minuto 90 reinician el partido |

Wokwi no tiene pieza nativa de sensor Hall, asi que se simula con un slide switch conectado como un A3144: switch a la izquierda = iman presente = LOW = lugar ocupado.

El reloj va acelerado: 1 s real = 1 minuto de partido, se detiene en el 90.

## Uso
1. Instalar la extension Wokwi Simulator (en VSCodium ya esta). Para compilar basta PlatformIO Core (`pip install platformio`).
2. Compilar: `pio run` (o el boton Build de PlatformIO).
3. Wokwi: `F1` > "Wokwi: Start Simulator". La primera vez pide licencia: `F1` > "Wokwi: Request a new License" (gratis, abre el navegador).
4. Para probar las luces, hacer clic en el LDR y mover el slider de lux.

`diagram.json` se genera con `python3 gen_diagram.py`; tambien se puede editar a mano o desde el editor visual de Wokwi.
