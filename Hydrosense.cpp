#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#define ALTURA_CAIXA 100.0f

#define PIN_TRIG 5
#define PIN_ECHO 18
#define PIN_DS18B20 4

#define PIN_POT_PH 32
#define PIN_POT_TURBIDEZ 35
#define PIN_POT_CLORO 34

#define LED_VERMELHO 25
#define LED_VERDE 27

#define LARGURA_TELA 128
#define ALTURA_TELA 64

Adafruit_SSD1306 display(
  LARGURA_TELA,
  ALTURA_TELA,
  &Wire,
  -1
);

OneWire oneWire(PIN_DS18B20);

DallasTemperature sensorTemp(&oneWire);

#define NIVEL_MIN 40

#define TEMP_MIN 18.0f
#define TEMP_MAX 30.0f

#define PH_MIN 6.5f
#define PH_MAX 8.5f

#define TURBIDEZ_MAX 5
#define CLORO_MIN 0.2f
#define CLORO_MAX 2.0f

float medir_distancia(void) {

  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duracao = pulseIn(PIN_ECHO, HIGH, 30000);

  if (duracao == 0) {
    return -1.0f;
  }

  return (float)duracao * 0.0343f / 2.0f;
}

void setup(void) {

  Serial.begin(115200);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  pinMode(PIN_POT_PH, INPUT);
  pinMode(PIN_POT_TURBIDEZ, INPUT);
  pinMode(PIN_POT_CLORO, INPUT);

  pinMode(LED_VERMELHO, OUTPUT);
  pinMode(LED_VERDE, OUTPUT);

  sensorTemp.begin();

  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("Erro ao inicializar OLED!");

  } else {

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);

    display.setCursor(10, 10);
    display.println("WATER");

    display.setCursor(10, 35);
    display.println("MONITOR");

    display.display();

    delay(1500);
  }
}

void loop(void) {

  float distancia = medir_distancia();

  int nivel = 0;

  bool sensorNivelOK = (distancia >= 0.0f);

  if (sensorNivelOK) {

    float altura_agua = ALTURA_CAIXA - distancia;

    altura_agua = constrain(
      altura_agua,
      0.0f,
      ALTURA_CAIXA
    );

    nivel = (int)(
      (altura_agua / ALTURA_CAIXA) * 100.0f
    );
  }

  sensorTemp.requestTemperatures();

  float temperatura = sensorTemp.getTempCByIndex(0);

  int leitura_ph = analogRead(PIN_POT_PH);
  int leitura_turbidez = analogRead(PIN_POT_TURBIDEZ);
  int leitura_cloro = analogRead(PIN_POT_CLORO);

  float pot_ph = (float)leitura_ph / 4095.0f;
  float pot_turbidez = (float)leitura_turbidez / 4095.0f;
  float pot_cloro = (float)leitura_cloro / 4095.0f;

  float ph = 4.0f + pot_ph * 6.0f;

  int turbidez = (int)(pot_turbidez * 60.0f);

  float cloro = pot_cloro * 3.0f;

  bool nivelOK =
    sensorNivelOK &&
    nivel >= NIVEL_MIN;

  bool temperaturaOK =
    temperatura >= TEMP_MIN &&
    temperatura <= TEMP_MAX;

  bool phOK =
    ph >= PH_MIN &&
    ph <= PH_MAX;

  bool turbidezOK =
    turbidez <= TURBIDEZ_MAX;

  bool cloroOK =
    cloro >= CLORO_MIN &&
    cloro <= CLORO_MAX;

  bool tudoOK =
    nivelOK &&
    temperaturaOK &&
    phOK &&
    turbidezOK &&
    cloroOK;

  const char *status;

  if (tudoOK) {

    status = "NORMAL";
    digitalWrite(LED_VERDE, HIGH);
    digitalWrite(LED_VERMELHO, LOW);
  } else {

    status = "CRITICO";

    digitalWrite(LED_VERDE, LOW);
    digitalWrite(LED_VERMELHO, HIGH);
  }

  Serial.printf(
    "Nivel: %d%% | Temp: %.1f C | "
    "pH: %.1f | Turb: %d NTU | "
    "Cloro: %.1f mg/L | Status: %s\n",
    nivel,
    temperatura,
    ph,
    turbidez,
    cloro,
    status
  );

  if (!tudoOK) {

    Serial.println("Parametros fora do limite:");

    if (!nivelOK)
      Serial.println("- Nivel da agua");

    if (!temperaturaOK)
      Serial.println("- Temperatura");

    if (!phOK)
      Serial.println("- pH");

    if (!turbidezOK)
      Serial.println("- Turbidez");

    if (!cloroOK)
      Serial.println("- Cloro");
  }

  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.printf(
    "NIVEL:%d%% TEMP:%.1fC",
    nivel,
    temperatura
  );

  display.drawLine(
    0, 10, 127, 10, SSD1306_WHITE
  );

  display.setCursor(0, 14);
  display.printf("pH: %.1f", ph);

  display.setCursor(0, 25);
  display.printf("Turbidez: %d NTU", turbidez);

  display.setCursor(0, 36);
  display.printf("Cloro: %.1f mg/L", cloro);

  display.setCursor(0, 47);
  display.printf("STATUS: %s", status);

  int larguraBarra = (nivel * 124) / 100;

  display.drawRect(
    0, 57, 128, 7, SSD1306_WHITE
  );

  if (larguraBarra > 0) {

    display.fillRect(
      2, 59, larguraBarra, 3, SSD1306_WHITE
    );
  }

  display.display();

  delay(1000);
}
