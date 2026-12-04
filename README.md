# Maqueta de estadio de futbol (ESP32 + Wokwi)

Proof of concept de los componentes, simulado en Wokwi desde VS Code.

| Componente | Pines | Que hace |
|---|---|---|
| OLED SSD1306 (0x3C) | SDA 21, SCL 22 | Rota cada 3 s: cancha 4-3-3 vs 4-4-2, jugador destacado, 3 anuncios. En gol muestra "GOOOL!" |
| 2 displays de 7 segmentos (catodo comun) + 2x 74HC595 | DIN 18, CLK 19 (compartidos con la matriz), latch 5 | Marcador: izquierda local, derecha visita (0-9). Una resistencia de 220 por display en el comun. El minuto, lugares libres y luces salen por el monitor serial |
| LDR + 2 grupos de LEDs blancos | AO 34, LEDs 25 y 26 | Luces automaticas con histeresis (prenden < 50 lux, apagan > 120 lux) y fade |
| Buzzer | 15 | Melodia de inicio, de gol, de estacionamiento lleno y silbato final |
| 4 Hall (A3144) -> 74HC165 -> matriz MAX7219 8x8 + 4 LED bicolor | 74HC165: Q7 35, CP 5, PL 4; matriz: DIN 18, CLK 19, CS 2; bicolor R 16/32/23/27, G 17/33/13/14 | Como la imagen de referencia: los Hall entran por el registro de desplazamiento (el CD74HC4067 no existe en Wokwi). Matriz: un cuadro 4x4 por lugar, relleno = ocupado, contorno = libre. Bicolor: rojo ocupado, verde libre |
| 2 botones | GPIO 0 (gol local), GPIO 12 (gol visita) | Suman gol. Tras el minuto 90 reinician el partido |

Wokwi no tiene pieza nativa de sensor Hall, asi que se simula con un slide switch conectado como un A3144: switch a la izquierda = iman presente = LOW = lugar ocupado.

El reloj va acelerado: 1 s real = 1 minuto de partido, se detiene en el 90.

## Uso
1. Instalar la extension Wokwi Simulator (en VSCodium ya esta). Para compilar basta PlatformIO Core (`pip install platformio`).
2. Compilar: `pio run` (o el boton Build de PlatformIO).
3. Wokwi: `F1` > "Wokwi: Start Simulator". La primera vez pide licencia: `F1` > "Wokwi: Request a new License" (gratis, abre el navegador).
4. Para probar las luces, hacer clic en el LDR y mover el slider de lux.

`diagram.json` se genera con `python3 gen_diagram.py`; tambien se puede editar a mano o desde el editor visual de Wokwi.
