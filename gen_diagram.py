#!/usr/bin/env python3
"""Genera diagram.json (python3 gen_diagram.py). Editar aqui y regenerar."""
import json
parts, conns = [], []
def part(t, i, x, y, attrs=None, rot=None):
    p = {"type": t, "id": i, "top": y, "left": x, "attrs": attrs or {}}
    if rot: p["rotate"] = int(rot)
    parts.append(p)
def wire(a, b, c="green"): conns.append([a, b, c, []])

part("board-esp32-devkit-c-v4", "esp", 0, 0)
GND = ["esp:GND.1", "esp:GND.2", "esp:GND.3"]

# Pantallas I2C (SDA=21, SCL=22)
part("board-ssd1306", "oled", 330, -230, {"i2cAddress": "0x3c"})
wire("oled:GND", "esp:GND.2", "black"); wire("oled:VCC", "esp:3V3", "red")
wire("oled:SDA", "esp:21", "blue"); wire("oled:SCL", "esp:22", "yellow")

# Marcador: 2 displays de 7 segmentos (catodo comun) manejados por 2x 74HC595 en cadena.
# Comparten DIN (18) y CLK (19) con la matriz MAX7219; el latch de los 595 es GPIO5.
part("wokwi-7segment", "segA", 330, -110, {"common": "cathode", "color": "red"})
part("wokwi-7segment", "segB", 450, -110, {"common": "cathode", "color": "red"})
part("wokwi-74hc595", "ssa", 330, 0)
part("wokwi-74hc595", "ssb", 450, 0)
for n, (ic, seg) in enumerate((("ssa", "segA"), ("ssb", "segB"))):
    for q, s in enumerate("ABCDEFG"): wire(f"{ic}:Q{q}", f"{seg}:{s}", "orange")
    part("wokwi-resistor", f"rcom{n}", 330 + n * 120, -150, {"value": "220"})
    wire(f"{seg}:COM", f"rcom{n}:1", "black"); wire(f"rcom{n}:2", "esp:GND.2", "black")
    wire(f"{ic}:VCC", "esp:3V3", "red"); wire(f"{ic}:MR", "esp:3V3", "red")
    wire(f"{ic}:GND", "esp:GND.2", "black"); wire(f"{ic}:OE", "esp:GND.2", "black")
    wire(f"{ic}:SHCP", "esp:19", "yellow"); wire(f"{ic}:STCP", "esp:5", "blue")
wire("esp:18", "ssa:DS", "orange"); wire("ssa:Q7S", "ssb:DS", "orange")

# Luces automaticas: LDR (AO=34) + 2 grupos de reflectores
part("wokwi-photoresistor-sensor", "ldr", -330, 40)
wire("ldr:VCC", "esp:3V3", "red"); wire("ldr:GND", "esp:GND.1", "black"); wire("ldr:AO", "esp:34", "orange")
for n, (pin, y) in enumerate([("25", -230), ("26", -110)]):
    for k in range(2):
        led, r = f"fl{n}{k}", f"rfl{n}{k}"
        part("wokwi-led", led, -330 + k * 60, y, {"color": "white"})
        part("wokwi-resistor", r, -330 + k * 60, y + 60, {"value": "220"}, 90)
        wire(f"esp:{pin}", f"{r}:1", "white"); wire(f"{r}:2", f"{led}:A", "white"); wire(f"{led}:C", "esp:GND.1", "black")

# Buzzer (GPIO15)
part("wokwi-buzzer", "bz", 360, 190, {"volume": "0.1"})
wire("bz:1", "esp:GND.3", "black"); wire("bz:2", "esp:15", "purple")

# Botones de gol (GPIO0 local, GPIO12 visitante)
part("wokwi-pushbutton", "btnL", -330, 190, {"color": "green", "label": "GOL LOCAL"})
part("wokwi-pushbutton", "btnV", -330, 270, {"color": "red", "label": "GOL VISIT"})
wire("btnL:1.l", "esp:GND.1", "black"); wire("btnL:2.r", "esp:0", "green")
wire("btnV:1.l", "esp:GND.1", "black"); wire("btnV:2.r", "esp:12", "red")

# Estacionamiento: 4 Hall A3144 (simulados con switch) -> 74HC165 -> ESP32 -> matriz MAX7219 8x8 + LED bicolor
# Switch izquierda = iman presente = LOW = lugar ocupado. Pull-up de 10k en cada entrada (A3144 es colector abierto).
Q7, CP, PL = "35", "19", "4"         # 74HC165 (CP comparte el reloj GPIO19)
DIN, CLK, CS = "18", "19", "2"       # MAX7219
SR = ["16", "32", "23", "27"]; SG = ["17", "33", "13", "14"]
part("wokwi-74hc165", "sr", 400, 520)
for p, t in (("VCC", "esp:3V3"), ("GND", "esp:GND.2"), ("CE", "esp:GND.2"), ("DS", "esp:GND.2"),
             ("D4", "esp:GND.2"), ("D5", "esp:GND.2"), ("D6", "esp:GND.2"), ("D7", "esp:GND.2")):
    wire(f"sr:{p}", t, "red" if p == "VCC" else "black")
wire("sr:Q7", f"esp:{Q7}", "orange"); wire("sr:CP", f"esp:{CP}", "yellow"); wire("sr:PL", f"esp:{PL}", "blue")
part("wokwi-max7219-matrix", "mx", 560, 260, {"color": "lime"})
wire("mx:VCC", "esp:3V3", "red"); wire("mx:GND", "esp:GND.2", "black")
wire("mx:DIN", f"esp:{DIN}", "orange"); wire("mx:CLK", f"esp:{CLK}", "yellow"); wire("mx:CS", f"esp:{CS}", "blue")
for i in range(4):
    x = -200 + i * 110
    part("wokwi-slide-switch", f"hall{i}", x, 520, {"value": "1"})
    part("wokwi-resistor", f"pu{i}", x + 10, 590, {"value": "10000"}, 90)
    part("wokwi-rgb-led", f"cp{i}", x + 10, 330, {"common": "cathode"})
    part("wokwi-resistor", f"rr{i}", x - 15, 400, {"value": "220"}, 90)
    part("wokwi-resistor", f"rg{i}", x + 25, 400, {"value": "220"}, 90)
    wire(f"hall{i}:1", "esp:GND.2", "black"); wire(f"hall{i}:2", f"sr:D{i}", "gray")
    wire(f"pu{i}:1", "esp:3V3", "red"); wire(f"pu{i}:2", f"sr:D{i}", "red")
    wire(f"esp:{SR[i]}", f"rr{i}:1", "red"); wire(f"rr{i}:2", f"cp{i}:R", "red")
    wire(f"esp:{SG[i]}", f"rg{i}:1", "green"); wire(f"rg{i}:2", f"cp{i}:G", "green")
    wire(f"cp{i}:COM", "esp:GND.2", "black")

json.dump({"version": 1, "author": "Fernando Andre Urrea Gonzalez", "editor": "wokwi",
           "parts": parts, "connections": conns, "dependencies": {}},
          open("diagram.json", "w"), indent=2)
print(len(parts), "partes,", len(conns), "conexiones")
