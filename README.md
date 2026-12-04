# Estadio ESP32

Maqueta de un estadio de futbol hecha con un ESP32 y simulada en Wokwi desde VS Code. Es una prueba de concepto de cada componente.

Materia: Sistemas Programables. Instituto Tecnologico de Tijuana.
Autor: Fernando Andre Urrea Gonzalez (C22211401).

## Que hace

Pantalla OLED: muestra la cancha con los jugadores, un jugador destacado y anuncios de publicidad. Cuando hay gol muestra "GOOOL!".

Marcador: dos displays de 7 segmentos, uno para el local y otro para la visita. Se manejan con dos 74HC595.

Luces automaticas: un sensor de luz (LDR) prende los reflectores cuando oscurece y los apaga cuando hay luz.

Buzzer: toca una melodia al iniciar, otra cuando hay gol, un aviso cuando el estacionamiento se llena y el silbato final.

Estacionamiento: 4 lugares. Cada uno tiene un sensor Hall y un LED bicolor, rojo si esta ocupado y verde si esta libre. Los sensores se leen con un 74HC165.

Botones: dos botones suman gol al local y a la visita. El reloj del partido va acelerado (1 segundo es 1 minuto) y el estado sale por el monitor serial.

## Como simularlo

1. Abrir la carpeta en VS Code con la extension Wokwi Simulator instalada.
2. Compilar con PlatformIO: pio run
3. Presionar F1 y elegir "Wokwi: Start Simulator". La primera vez pide una licencia gratis ("Wokwi: Request a new License").

En Wokwi no existe el sensor Hall, asi que se simula con un switch: a la izquierda hay un iman (lugar ocupado) y a la derecha no (lugar libre).

## Archivos

src/main.cpp: el programa.
diagram.json: el circuito de Wokwi (se genera con gen_diagram.py).
wokwi.toml y platformio.ini: configuracion del simulador y de la compilacion.
