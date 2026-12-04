// firmware/bomba_esp32/bomba_esp32.ino
// ESP32 que mide caudal (sensor de flujo), vibración y temperatura (MPU6050)
// y publica un JSON por MQTT cada ~1 segundo.
// Biblioteca a instalar (Library Manager): "PubSubClient". Wire y WiFi ya vienen con el ESP32.
// Conexiones:
//   Sensor de flujo  señal (amarillo) -> D27 | rojo -> 3V3 | negro -> GND
//   MPU6050          SDA -> D21 | SCL -> D22 | VCC -> 3V3 | GND -> GND
// La bomba se alimenta aparte, con su eliminador de 5 V; no pasa por el ESP32.
// OJO: sin calibrar. Los valores son lecturas de los sensores, no mediciones calibradas.
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <time.h>
#include "secrets.h"

#define PIN_CAUDAL 27
#define MPU_ADDR 0x68
const float PULSOS_POR_LMIN = 7.5;         // YF-S201: frecuencia (Hz) = 7.5 x caudal (L/min). CALIBRAR.
const char* DEVICE = "bomba-01";
const char* RUN_ID = "run-001";            // cambia el número en cada corrida experimental

WiFiClient wifi;
PubSubClient mqtt(wifi);

volatile unsigned long pulsos = 0;         // el sensor de caudal manda pulsos; los contamos
void IRAM_ATTR contarPulso() { pulsos++; }

// Vibración = desviación estándar de la magnitud de la aceleración (en g) durante 50 muestras (~0.5 s).
float leerVibracion() {
  const int N = 50;
  float suma = 0, suma2 = 0;
  for (int i = 0; i < N; i++) {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);                      // primer registro de aceleración
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)6);
    if (Wire.available() < 6) return NAN;  // el sensor no responde
    float ax = (int16_t)((Wire.read() << 8) | Wire.read());
    float ay = (int16_t)((Wire.read() << 8) | Wire.read());
    float az = (int16_t)((Wire.read() << 8) | Wire.read());
    float g = sqrtf(ax * ax + ay * ay + az * az) / 16384.0;   // escala de +-2 g
    suma += g; suma2 += g * g;
    delay(10);
  }
  float media = suma / N;
  float varianza = suma2 / N - media * media;
  return sqrtf(varianza > 0 ? varianza : 0);
}

// Temperatura del chip del MPU6050 (en °C). No es la temperatura del motor, pero cambia si la bomba se calienta.
float leerTemperatura() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x41);                        // registro de temperatura
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)2);
  if (Wire.available() < 2) return NAN;
  int16_t crudo = (int16_t)((Wire.read() << 8) | Wire.read());
  return crudo / 340.0 + 36.53;            // fórmula del fabricante
}

void conectarMqtt() {
  char temaEstado[48];
  snprintf(temaEstado, sizeof(temaEstado), "motor/%s/estado", DEVICE);
  while (!mqtt.connected()) {
    // Last Will: si el ESP32 se cae, el broker publica "offline" por él.
    Serial.printf("Conectando a MQTT %s:1883 ...\n", MQTT_HOST);
    if (mqtt.connect(DEVICE, MQTT_USER, MQTT_PASS, temaEstado, 1, true, "{\"estado\":\"offline\"}")) {
      mqtt.publish(temaEstado, "{\"estado\":\"online\"}", true);
      Serial.println("MQTT conectado");
    } else {
      Serial.printf("MQTT fallo (codigo %d): revisa IP, usuario, clave y firewall\n", mqtt.state());
      delay(2000);                         // reintenta cada 2 s
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_CAUDAL, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_CAUDAL), contarPulso, FALLING);
  Wire.begin(21, 22);
  Wire.beginTransmission(MPU_ADDR);       // despierta el MPU6050 (viene dormido)
  Wire.write(0x6B); Wire.write(0);
  Wire.endTransmission();
  Serial.printf("Conectando a la red WiFi %s ", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.printf("\nWiFi conectado. IP del ESP32: %s\n", WiFi.localIP().toString().c_str());
  configTime(0, 0, "pool.ntp.org");        // hora real por internet (marca de tiempo)
  mqtt.setServer(MQTT_HOST, 1883);
  mqtt.setBufferSize(512);                 // el JSON es más grande que el tamaño por defecto
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) WiFi.reconnect();
  if (!mqtt.connected()) conectarMqtt();
  mqtt.loop();

  static unsigned long ultimo = 0;
  unsigned long ahoraMs = millis();
  if (ahoraMs - ultimo < 1000) return;     // muestreo: ~1 lectura por segundo (1 Hz)
  float dt = (ahoraMs - ultimo) / 1000.0;  // segundos reales desde la lectura anterior
  ultimo = ahoraMs;

  noInterrupts(); unsigned long p = pulsos; pulsos = 0; interrupts();
  float caudal = (p / dt) / PULSOS_POR_LMIN;                       // pulsos por segundo -> L/min
  float vibracion = leerVibracion();
  float temperatura = leerTemperatura();
  if (isnan(vibracion) || isnan(temperatura)) return;              // lectura inválida: no se publica

  time_t ahora = time(nullptr);
  if (ahora < 100000) return;              // todavía no hay hora de internet
  char ts[25]; strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%SZ", gmtime(&ahora));

  char tema[48], json[320];
  snprintf(tema, sizeof(tema), "motor/%s/telemetria", DEVICE);
  snprintf(json, sizeof(json),
    "{\"deviceId\":\"%s\",\"runId\":\"%s\",\"ts\":\"%s\","
    "\"lecturas\":{\"caudal_Lmin\":%.2f,\"vibracion_g\":%.4f,\"temperatura_C\":%.1f},"
    "\"unidades\":{\"caudal_Lmin\":\"L/min\",\"vibracion_g\":\"g\",\"temperatura_C\":\"°C\"}}",
    DEVICE, RUN_ID, ts, caudal, vibracion, temperatura);
  mqtt.publish(tema, json);
  Serial.println(json);                    // también se ve en el Monitor Serie
}
