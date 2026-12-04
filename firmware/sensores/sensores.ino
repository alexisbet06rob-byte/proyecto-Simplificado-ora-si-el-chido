// sensores.ino
// Prueba SOLO el hardware: sin WiFi ni MQTT. Imprime caudal, vibración y temperatura cada segundo.
// Conexiones: MPU6050 SDA -> D21, SCL -> D22, VCC -> 3V3, GND -> GND | Flujo amarillo -> D27, rojo -> 3V3, negro -> GND
#include <Wire.h>

#define PIN_CAUDAL 27
#define MPU_ADDR 0x68
const float PULSOS_POR_LMIN = 7.5;   // YF-S201: frecuencia (Hz) = 7.5 x caudal (L/min)

volatile unsigned long pulsos = 0;
void IRAM_ATTR contarPulso() { pulsos++; }

float leerVibracion() {              // desviación estándar de la aceleración (g) en ~0.5 s
  const int N = 50;
  float suma = 0, suma2 = 0;
  for (int i = 0; i < N; i++) {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)6);
    if (Wire.available() < 6) return NAN;   // el MPU6050 no responde
    float ax = (int16_t)((Wire.read() << 8) | Wire.read());
    float ay = (int16_t)((Wire.read() << 8) | Wire.read());
    float az = (int16_t)((Wire.read() << 8) | Wire.read());
    float g = sqrtf(ax * ax + ay * ay + az * az) / 16384.0;
    suma += g; suma2 += g * g;
    delay(10);
  }
  float media = suma / N;
  float varianza = suma2 / N - media * media;
  return sqrtf(varianza > 0 ? varianza : 0);
}

float leerTemperatura() {            // temperatura del chip del MPU6050, en °C
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x41);
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)2);
  if (Wire.available() < 2) return NAN;
  int16_t crudo = (int16_t)((Wire.read() << 8) | Wire.read());
  return crudo / 340.0 + 36.53;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_CAUDAL, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_CAUDAL), contarPulso, FALLING);
  Wire.begin(21, 22);
  Wire.beginTransmission(MPU_ADDR);  // despierta el MPU6050
  Wire.write(0x6B); Wire.write(0);
  byte error = Wire.endTransmission();
  Serial.println(error == 0 ? "MPU6050 encontrado" : "MPU6050 NO responde: revisa VCC, GND, SDA y SCL");
}

void loop() {
  static unsigned long ultimo = 0;
  unsigned long ahora = millis();
  float dt = (ahora - ultimo) / 1000.0;
  if (dt < 1.0) return;
  ultimo = ahora;
  noInterrupts(); unsigned long p = pulsos; pulsos = 0; interrupts();
  float caudal = (p / dt) / PULSOS_POR_LMIN;
  float vib = leerVibracion();
  float temp = leerTemperatura();
  Serial.printf("pulsos=%lu  caudal=%.2f L/min  vibracion=%.4f g  temperatura=%.1f C\n", p, caudal, vib, temp);
}
