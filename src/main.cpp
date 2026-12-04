// Maqueta de estadio de futbol - proof of concept (ESP32 + Wokwi)
// Componentes: OLED (jugadores/publicidad), 2 displays de 7 segmentos (marcador), luces automaticas (LDR),
// buzzer (melodias), estacionamiento (Hall + LED bicolor).
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------- Pines ----------
const int PIN_SDA = 21, PIN_SCL = 22;
const int PIN_LDR = 34;
const int PIN_FLOOD[2] = {25, 26};
const int PIN_BUZZER = 15;
const int PIN_BTN_LOCAL = 0, PIN_BTN_VISIT = 12;
const int N_SPOTS = 4;
// 74HC165 (lee los 4 Hall) y matriz MAX7219 8x8
const int PIN_165_Q7 = 35, PIN_165_PL = 4;   // el reloj es PIN_BUS_CLK
// Bus compartido: matriz MAX7219 + 2x 74HC595 (marcador) + reloj del 74HC165
const int PIN_BUS_DIN = 18, PIN_BUS_CLK = 19, PIN_MX_CS = 2, PIN_595_LATCH = 5;
const int PIN_MX_DIN = PIN_BUS_DIN, PIN_MX_CLK = PIN_BUS_CLK, PIN_165_CP = PIN_BUS_CLK;
const int PIN_SPOT_R[N_SPOTS] = {16, 32, 23, 27};
const int PIN_SPOT_G[N_SPOTS] = {17, 33, 13, 14};

// Canales LEDC
const int CH_BUZZER = 0, CH_FLOOD0 = 1;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);

// ---------- Estado del partido ----------
int scoreLocal = 0, scoreVisit = 0;
int minuteGame = 0;                 // 1 s real = 1 min de partido
unsigned long lastMinute = 0;
unsigned long goalUntil = 0;        // OLED muestra GOOOL hasta este momento

// ---------- Buzzer: melodias sin bloquear ----------
struct Note { uint16_t f; uint16_t ms; };
const Note M_START[] = {{523,120},{659,120},{784,120},{1047,300}};
const Note M_GOAL[]  = {{784,120},{784,120},{784,120},{988,200},{880,120},{988,120},{1175,400},
                        {0,80},{1175,120},{1319,120},{1568,500}};
const Note M_FULL[]  = {{880,150},{0,80},{880,150}};
const Note M_END[]   = {{1000,500},{0,100},{1000,500},{0,100},{1000,900}};
const Note* melody = nullptr; int melodyLen = 0, melodyIdx = 0; unsigned long noteEnd = 0;

void playMelody(const Note* m, int n) { melody = m; melodyLen = n; melodyIdx = -1; noteEnd = 0; }
#define PLAY(m) playMelody(m, sizeof(m) / sizeof(m[0]))

void updateBuzzer() {
  if (!melody || millis() < noteEnd) return;
  if (++melodyIdx >= melodyLen) { ledcWrite(CH_BUZZER, 0); melody = nullptr; return; }
  const Note& n = melody[melodyIdx];
  if (n.f) ledcWriteTone(CH_BUZZER, n.f); else ledcWrite(CH_BUZZER, 0);
  noteEnd = millis() + n.ms;
}

// ---------- Luces automaticas ----------
bool lightsOn = false;
int duty[2] = {0, 0};
unsigned long lastFade = 0;

float readLux() {  // formula del ejemplo oficial de Wokwi (GAMMA 0.7, RL10 50k)
  long s = 0; for (int i = 0; i < 8; i++) s += analogRead(PIN_LDR);
  float raw = constrain(s / 8.0f, 1.0f, 4094.0f);
  float res = 10000.0f * raw / (4095.0f - raw);
  return pow(50e3f * pow(10, 0.7f) / res, 1.0f / 0.7f);
}

void updateLights() {
  static unsigned long lastRead = 0;
  if (millis() - lastRead > 300) {
    lastRead = millis();
    float lux = readLux();
    bool prev = lightsOn;
    if (!lightsOn && lux < 50) lightsOn = true;        // histeresis: prende <50 lux
    else if (lightsOn && lux > 120) lightsOn = false;  // apaga >120 lux
    if (prev != lightsOn) Serial.printf("Luces %s (%.0f lux)\r\n", lightsOn ? "ON" : "OFF", lux);
  }
  bool flash = millis() < goalUntil;  // durante un gol los reflectores parpadean
  int target[2];
  for (int i = 0; i < 2; i++)
    target[i] = flash ? (((millis() / 150) % 2 == i) ? 255 : 30) : (lightsOn ? 255 : 0);
  if (millis() - lastFade > 8) {
    lastFade = millis();
    for (int i = 0; i < 2; i++) {
      duty[i] += (target[i] > duty[i]) ? 5 : (target[i] < duty[i] ? -5 : 0);
      duty[i] = constrain(duty[i], 0, 255);
      ledcWrite(CH_FLOOD0 + i, duty[i]);
    }
  }
}

// ---------- Estacionamiento ----------
bool occupied[N_SPOTS];
int freeSpots() { int f = 0; for (bool o : occupied) f += !o; return f; }

uint8_t read165() {  // D0..D7 -> bit0..bit7 (el primer bit que sale es D7)
  digitalWrite(PIN_165_PL, LOW); delayMicroseconds(5); digitalWrite(PIN_165_PL, HIGH);
  uint8_t v = 0;
  for (int i = 0; i < 8; i++) {
    v = (v << 1) | digitalRead(PIN_165_Q7);
    digitalWrite(PIN_165_CP, HIGH); delayMicroseconds(2); digitalWrite(PIN_165_CP, LOW);
  }
  return v;
}

void mxSend(uint8_t reg, uint8_t val) {
  digitalWrite(PIN_MX_CS, LOW);
  shiftOut(PIN_MX_DIN, PIN_MX_CLK, MSBFIRST, reg);
  shiftOut(PIN_MX_DIN, PIN_MX_CLK, MSBFIRST, val);
  digitalWrite(PIN_MX_CS, HIGH);
}

void mxInit() {
  mxSend(0x0F, 0); mxSend(0x09, 0); mxSend(0x0B, 7); mxSend(0x0A, 4); mxSend(0x0C, 1);
  for (int r = 1; r <= 8; r++) mxSend(r, 0);
}

// Cada lugar es un cuadro de 4x4: relleno = ocupado, solo contorno = libre
void drawMatrix() {
  const uint8_t FULL[4] = {0xF, 0xF, 0xF, 0xF}, RING[4] = {0xF, 0x9, 0x9, 0xF};
  for (int row = 0; row < 8; row++) {
    int sy = row / 4, ry = row % 4, line = 0;
    for (int sx = 0; sx < 2; sx++) {
      int spot = sy * 2 + sx;
      line |= (occupied[spot] ? FULL[ry] : RING[ry]) << (sx ? 0 : 4);
    }
    mxSend(row + 1, line);
  }
}

void updateParking() {
  int before = freeSpots();
  uint8_t bits = read165();
  for (int i = 0; i < N_SPOTS; i++) {
    occupied[i] = !(bits & (1 << i));                // Hall A3144: iman presente = LOW
    digitalWrite(PIN_SPOT_R[i], occupied[i]);        // bicolor: rojo ocupado
    digitalWrite(PIN_SPOT_G[i], !occupied[i]);       // verde libre
  }
  static uint8_t lastBits = 0xFF;
  if (bits != lastBits) { lastBits = bits; drawMatrix(); }
  int now = freeSpots();
  if (now != before) {
    Serial.printf("Estacionamiento: %d libres\r\n", now);
    if (now == 0) PLAY(M_FULL);
  }
}

// ---------- Marcador: 2 displays de 7 segmentos (catodo comun) via 2x 74HC595 ----------
// Bits: Q0..Q6 = segmentos A..G
const uint8_t SEG[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

void showScore() {
  // El primer byte enviado queda en el ultimo 595 (visitante), el segundo en el primero (local)
  shiftOut(PIN_BUS_DIN, PIN_BUS_CLK, MSBFIRST, SEG[scoreVisit % 10]);
  shiftOut(PIN_BUS_DIN, PIN_BUS_CLK, MSBFIRST, SEG[scoreLocal % 10]);
  digitalWrite(PIN_595_LATCH, HIGH); digitalWrite(PIN_595_LATCH, LOW);
}

void updateScoreboard() {
  static int lastL = -1, lastV = -1;
  if (scoreLocal != lastL || scoreVisit != lastV) { lastL = scoreLocal; lastV = scoreVisit; showScore(); }
  static int lastMin = -1;            // una linea de estado por cada minuto de partido
  if (minuteGame != lastMin) {
    lastMin = minuteGame;
    Serial.printf("%02d' | LOC %d - %d VIS | Lugares libres: %d | Luces: %s\r\n",
                  minuteGame, scoreLocal, scoreVisit, freeSpots(), lightsOn ? "ON" : "OFF");
  }
}

// ---------- OLED: jugadores y publicidad ----------
struct Player { const char* name; const char* pos; int num; };
const Player PLAYERS[] = {
  {"R. Medina", "Portero", 1}, {"C. Duarte", "Defensa", 4},
  {"L. Ibarra", "Medio", 8},   {"A. Soto", "Delantero", 9}, {"J. Navarro", "Extremo", 11},
};
const char* ADS[][3] = {
  {"TACOS", "EL GOL", "2x1 en tu entrada"},
  {"ITT SPORT", "LIGA TEC", "Inscribete hoy"},
  {"REFRESCOS", "LA JUGADA", "Siempre fria"},
};
// Formaciones (x,y) sobre la cancha: local 4-3-3 (izq), visita 4-4-2 (der, espejo)
const int8_t F433[11][2] = {{6,38},{22,20},{22,31},{22,45},{22,56},{40,24},{40,38},{40,52},{56,22},{56,38},{56,54}};
const int8_t F442[11][2] = {{6,38},{22,20},{22,31},{22,45},{22,56},{40,20},{40,31},{40,45},{40,56},{56,30},{56,46}};

void slideField() {
  oled.setTextSize(1); oled.setCursor(0, 0); oled.print("LOCAL 4-3-3 vs 4-4-2");
  oled.drawRect(0, 12, 128, 52, SSD1306_WHITE);
  oled.drawFastVLine(64, 12, 52, SSD1306_WHITE);
  oled.drawCircle(64, 38, 8, SSD1306_WHITE);
  oled.drawRect(0, 24, 14, 28, SSD1306_WHITE); oled.drawRect(114, 24, 14, 28, SSD1306_WHITE);
  for (int i = 0; i < 11; i++) {
    oled.fillCircle(F433[i][0] + 2, F433[i][1] + 2, 2, SSD1306_WHITE);
    oled.drawCircle(125 - F442[i][0], F442[i][1] + 2, 2, SSD1306_WHITE);
  }
}

void slidePlayer(int idx) {
  const Player& p = PLAYERS[idx];
  oled.setTextSize(1); oled.setCursor(0, 0); oled.print("JUGADOR DESTACADO");
  oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);
  oled.setTextSize(4); oled.setCursor(0, 20); oled.printf("%d", p.num);
  oled.setTextSize(1); oled.setCursor(52, 24); oled.print(p.name);
  oled.setCursor(52, 38); oled.print(p.pos);
  oled.setCursor(52, 52); oled.print("Equipo local");
}

void slideAd(int idx) {
  oled.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  oled.fillRect(0, 0, 128, 14, SSD1306_WHITE);
  oled.setTextColor(SSD1306_BLACK); oled.setTextSize(1);
  oled.setCursor(40, 3); oled.print("PUBLICIDAD");
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(2);
  int w = strlen(ADS[idx][0]) * 12; oled.setCursor((128 - w) / 2, 20); oled.print(ADS[idx][0]);
  w = strlen(ADS[idx][1]) * 12; oled.setCursor((128 - w) / 2, 38); oled.print(ADS[idx][1]);
  oled.setTextSize(1);
  w = strlen(ADS[idx][2]) * 6; oled.setCursor((128 - w) / 2, 55); oled.print(ADS[idx][2]);
}

void slideGoal() {
  bool inv = (millis() / 200) % 2;
  oled.fillRect(0, 0, 128, 64, inv ? SSD1306_WHITE : SSD1306_BLACK);
  oled.setTextColor(inv ? SSD1306_BLACK : SSD1306_WHITE);
  oled.setTextSize(3); oled.setCursor(10, 8); oled.print("GOOOL!");
  oled.setTextSize(2); oled.setCursor(34, 42); oled.printf("%d - %d", scoreLocal, scoreVisit);
  oled.setTextColor(SSD1306_WHITE);
}

void updateOled() {
  static unsigned long last = 0, lastSlide = 0;
  static int slide = 0, playerIdx = 0, adIdx = 0;
  if (millis() - last < 100) return;
  last = millis();
  if (millis() >= goalUntil && millis() - lastSlide > 3000) {
    lastSlide = millis(); slide = (slide + 1) % 6;
    if (slide == 1 || slide == 3) playerIdx = (playerIdx + 1) % 5;
    if (slide == 2 || slide == 4 || slide == 5) adIdx = (adIdx + 1) % 3;
  }
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE);
  if (millis() < goalUntil) slideGoal();
  else if (slide == 0) slideField();
  else if (slide == 1 || slide == 3) slidePlayer(playerIdx);
  else slideAd(adIdx);
  oled.display();
}

// ---------- Botones y reloj ----------
void goal(bool local) {
  if (minuteGame >= 90) { scoreLocal = scoreVisit = 0; minuteGame = 0; lastMinute = millis(); return; }  // reinicia
  (local ? scoreLocal : scoreVisit)++;
  goalUntil = millis() + 3000;
  PLAY(M_GOAL);
  Serial.printf("GOL %s -> %d-%d\r\n", local ? "local" : "visita", scoreLocal, scoreVisit);
}

void updateButtons() {
  static bool prevL = HIGH, prevV = HIGH;
  static unsigned long lastPress = 0;
  bool l = digitalRead(PIN_BTN_LOCAL), v = digitalRead(PIN_BTN_VISIT);
  if (millis() - lastPress > 250) {
    if (prevL == HIGH && l == LOW) { goal(true); lastPress = millis(); }
    if (prevV == HIGH && v == LOW) { goal(false); lastPress = millis(); }
  }
  prevL = l; prevV = v;
}

void updateClock() {
  if (minuteGame < 90 && millis() - lastMinute >= 1000) {
    lastMinute = millis();
    if (++minuteGame == 90) PLAY(M_END);
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
  pinMode(PIN_BTN_LOCAL, INPUT_PULLUP); pinMode(PIN_BTN_VISIT, INPUT_PULLUP);
  for (int i = 0; i < N_SPOTS; i++) {
    pinMode(PIN_SPOT_R[i], OUTPUT); pinMode(PIN_SPOT_G[i], OUTPUT);
  }
  pinMode(PIN_165_Q7, INPUT); pinMode(PIN_165_CP, OUTPUT); pinMode(PIN_165_PL, OUTPUT);
  digitalWrite(PIN_165_PL, HIGH);
  pinMode(PIN_595_LATCH, OUTPUT); digitalWrite(PIN_595_LATCH, LOW);
  pinMode(PIN_MX_DIN, OUTPUT); pinMode(PIN_MX_CLK, OUTPUT); pinMode(PIN_MX_CS, OUTPUT);
  digitalWrite(PIN_MX_CS, HIGH);
  mxInit();
  ledcSetup(CH_BUZZER, 2000, 8); ledcAttachPin(PIN_BUZZER, CH_BUZZER);
  for (int i = 0; i < 2; i++) { ledcSetup(CH_FLOOD0 + i, 5000, 8); ledcAttachPin(PIN_FLOOD[i], CH_FLOOD0 + i); }
  analogReadResolution(12);

  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("OLED no encontrada");
  PLAY(M_START);
  for (unsigned long t = millis(); millis() - t < 1200;) updateBuzzer();
  lastMinute = millis();
  Serial.println("Estadio listo");
}

void loop() {
  updateClock();
  updateButtons();
  updateParking();
  updateLights();
  updateBuzzer();
  updateScoreboard();
  updateOled();
}
