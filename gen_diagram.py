#!/usr/bin/env python3
"""Genera diagram.json (python3 gen_diagram.py). Layout ordenado por lado del ESP32.
ESP32 en (0,0): pines izq x=5, der x=101 (y de cada pin en ESP_Y)."""
import json
parts, conns = [], []
def part(t, i, x, y, attrs=None):
    parts.append({"type": t, "id": i, "top": y, "left": x, "attrs": attrs or {}})
def wire(a, b, c="green"): conns.append([a, b, c, []])

part("board-esp32-devkit-c-v4", "esp", 0, 0)

# ================= IZQUIERDA: luces (LDR + reflectores), buzzer, botones, bicolor 1 y 2 =================
# LDR: AO alineado con el pin VP (y=48) -> cable recto
part("wokwi-photoresistor-sensor", "ldr", -250, 2)
wire("ldr:AO", "esp:VP", "orange"); wire("ldr:VCC", "esp:3V3", "red"); wire("ldr:GND", "esp:GND.1", "black")

def bicolor(n, left, top, pinR, pinG, gnd):
    """resistencias pegadas al ESP (lado izq), LED mas a la izquierda"""
    part("wokwi-resistor", f"rr{n}", left, top, {"value": "220"})
    part("wokwi-resistor", f"rg{n}", left, top + 14, {"value": "220"})
    part("wokwi-rgb-led", f"cp{n}", left - 110, top - 6, {"common": "cathode"})
    wire(f"esp:{pinR}", f"rr{n}:2", "red"); wire(f"esp:{pinG}", f"rg{n}:2", "green")
    wire(f"rr{n}:1", f"cp{n}:R", "red"); wire(f"rg{n}:1", f"cp{n}:G", "green")
    wire(f"cp{n}:COM", gnd, "black")

bicolor(0, -70, 80, "32", "33", "esp:GND.1")      # lugar 1

# reflectores: 2 LED blancos en GPIO25, cada uno con su resistencia
part("wokwi-resistor", "rfl0", -70, 190, {"value": "220"})
part("wokwi-resistor", "rfl1", -70, 205, {"value": "220"})
part("wokwi-led", "fl0", -180, 175, {"color": "white"})
part("wokwi-led", "fl1", -130, 175, {"color": "white"})
wire("esp:25", "rfl0:2", "white"); wire("rfl0:2", "rfl1:2", "white")
wire("rfl0:1", "fl1:A", "white"); wire("rfl1:1", "fl0:A", "white")
wire("fl0:C", "fl1:C", "black"); wire("fl1:C", "esp:GND.1", "black")

# buzzer (GPIO26) y botones (GPIO27 local, GPIO14 visita)
part("wokwi-buzzer", "bz", -130, 270, {"volume": "0.1"})
wire("esp:26", "bz:2", "purple"); wire("bz:1", "esp:GND.1", "black")
part("wokwi-pushbutton", "btnL", -150, 350, {"color": "green", "label": "GOL LOCAL"})
part("wokwi-pushbutton", "btnV", -150, 420, {"color": "red", "label": "GOL VISIT"})
wire("esp:27", "btnL:2.r", "green"); wire("btnL:1.r", "btnV:1.r", "black"); wire("btnV:1.r", "esp:GND.1", "black")
wire("esp:14", "btnV:2.r", "red")

bicolor(1, -70, 500, "12", "13", "esp:GND.1")    # lugar 2

# ================= DERECHA: OLED, LCD (I2C), 74HC165 + Hall, bicolor 3 y 4 =================
part("board-ssd1306", "oled", 190, -120, {"i2cAddress": "0x3c"})
part("wokwi-lcd1602", "lcd", 190, 10, {"pins": "i2c"})
for d in ("oled", "lcd"):
    wire(f"{d}:SDA", "esp:19", "blue"); wire(f"{d}:SCL", "esp:18", "yellow")
wire("oled:VCC", "esp:3V3", "red"); wire("lcd:VCC", "oled:VCC", "red")
wire("oled:GND", "esp:GND.2", "black"); wire("lcd:GND", "oled:GND", "black")

# estacionamiento: Hall (switch + pull-up) -> 74HC165 -> ESP32
part("wokwi-74hc165", "sr", 230, 300)
for i in range(4):
    x = 150 + i * 70
    part("wokwi-slide-switch", f"hall{i}", x, 230)
    part("wokwi-resistor", f"pu{i}", x - 15, 190, {"value": "10000"})
for i in range(4):
    wire(f"hall{i}:2", f"sr:D{i}", "gray"); wire(f"pu{i}:2", f"hall{i}:2", "red")
    wire(f"pu{i}:1", f"pu{i+1}:1" if i < 3 else "esp:3V3", "red")
    wire(f"hall{i}:1", f"hall{i+1}:1" if i < 3 else "esp:GND.3", "black")
for p in ("D4", "D5", "D6", "D7", "DS", "CE"): wire(f"sr:{p}", "sr:GND", "black")
wire("sr:GND", "esp:GND.3", "black"); wire("sr:VCC", "esp:3V3", "red")
wire("sr:Q7", "esp:5", "orange"); wire("sr:CP", "esp:17", "yellow"); wire("sr:PL", "esp:16", "blue")

bicolor_r = lambda n, left, top, pr, pg: None
def bicolor_right(n, left, top, pinR, pinG):
    part("wokwi-resistor", f"rr{n}", left, top, {"value": "220"})
    part("wokwi-resistor", f"rg{n}", left, top + 14, {"value": "220"})
    part("wokwi-rgb-led", f"cp{n}", left + 80, top - 6, {"common": "cathode"})
    wire(f"esp:{pinR}", f"rr{n}:1", "red"); wire(f"esp:{pinG}", f"rg{n}:1", "green")
    wire(f"rr{n}:2", f"cp{n}:R", "red"); wire(f"rg{n}:2", f"cp{n}:G", "green")
    wire(f"cp{n}:COM", "esp:GND.3", "black")
bicolor_right(2, 140, 400, "4", "0")      # lugar 3
bicolor_right(3, 140, 500, "2", "15")     # lugar 4

json.dump({"version": 1, "author": "Fernando Andre Urrea Gonzalez", "editor": "wokwi",
           "parts": parts, "connections": conns, "dependencies": {}},
          open("diagram.json", "w"), indent=2)
print(len(parts), "partes,", len(conns), "conexiones")
