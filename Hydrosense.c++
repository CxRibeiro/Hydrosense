#include <Wire.h>                 // Biblioteca para comunicação I2C com o display OLED
#include <Adafruit_GFX.h>         // Biblioteca para desenhar textos, linhas e figuras
#include <Adafruit_SSD1306.h>     // Biblioteca para controlar o display OLED SSD1306
#include <OneWire.h>             // Biblioteca do protocolo OneWire, usado pelo DS18B20
#include <DallasTemperature.h>   // Biblioteca para leitura da temperatura do DS18B20

// Define a altura total da caixa em centímetros
#define ALTURA_CAIXA 100.0f

// Define os pinos GPIO utilizados pelos sensores
#define PIN_TRIG 5               // Envia o pulso para iniciar a medição ultrassônica
#define PIN_ECHO 18              // Recebe o pulso de retorno do sensor ultrassônico
#define PIN_DS18B20 4            // Pino de comunicação com o sensor de temperatura

// POTENCIOMETROS: uma entrada analogica independente para cada parametro
#define PIN_POT_PH 32            // Potenciometro do pH (direita)
#define PIN_POT_TURBIDEZ 35      // Potenciometro da turbidez (centro)
#define PIN_POT_CLORO 34         // Potenciometro do cloro (esquerda)

// Define os pinos GPIO dos LEDs
#define LED_VERMELHO 25          // Indica pelo menos um parâmetro inadequado
#define LED_VERDE 27             // Indica que todos os parâmetros estão adequados

// Define a resolução do display OLED em pixels
#define LARGURA_TELA 128
#define ALTURA_TELA 64
// Cria o objeto do display utilizando I2C e sem pino de reset dedicado (-1)
Adafruit_SSD1306 display(
  LARGURA_TELA,
  ALTURA_TELA,
  &Wire,
  -1
);

// Configura o protocolo OneWire para o sensor DS18B20
OneWire oneWire(PIN_DS18B20);

// Cria o objeto responsável pela leitura da temperatura
DallasTemperature sensorTemp(&oneWire);

// Limites utilizados para verificar os parâmetros da simulação
// São critérios do protótipo, não uma análise completa de potabilidade.
#define NIVEL_MIN 40           // Nível mínimo da água: 40%

#define TEMP_MIN 18.0f         // Temperatura mínima: 18 °C
#define TEMP_MAX 30.0f         // Temperatura máxima: 30 °C

#define PH_MIN 6.5f            // pH mínimo aceito na simulação
#define PH_MAX 8.5f            // pH máximo aceito na simulação

#define TURBIDEZ_MAX 5         // Turbidez máxima: 5 NTU
#define CLORO_MIN 0.2f         // Cloro residual livre mínimo: 0,2 mg/L
#define CLORO_MAX 2.0f         // Cloro residual livre máximo adotado: 2,0 mg/L


// =====================================================
// FUNÇÃO RESPONSÁVEL PELA MEDIÇÃO DA DISTÂNCIA
// =====================================================

float medir_distancia(void) {

  // Garante que o pino TRIG comece em nível baixo
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);          // Aguarda 2 microssegundos

  // Envia um pulso de 10 microssegundos para iniciar a medição
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // Mede o tempo em que ECHO permanece HIGH, com limite de 30 ms
  long duracao = pulseIn(PIN_ECHO, HIGH, 30000);

  // Se não houver resposta do sensor, retorna -1 indicando erro
  if (duracao == 0) {
    return -1.0f;
  }
  // Distância = tempo × velocidade do som / 2
  // Divide por 2 porque o som percorre ida e volta
  return (float)duracao * 0.0343f / 2.0f;
}


// =====================================================
// SETUP - EXECUTADO UMA VEZ AO INICIAR O ESP32
// =====================================================

void setup(void) {

  // Inicia a comunicação serial na velocidade de 115200 bits/s
  Serial.begin(115200);
  // Configura os pinos do sensor ultrassônico
  pinMode(PIN_TRIG, OUTPUT);      // TRIG envia sinais
  pinMode(PIN_ECHO, INPUT);       // ECHO recebe sinais

  // Configura os tres potenciometros como entradas analogicas independentes
  pinMode(PIN_POT_PH, INPUT);
  pinMode(PIN_POT_TURBIDEZ, INPUT);
  pinMode(PIN_POT_CLORO, INPUT);

  // Configura os LEDs como saídas digitais
  pinMode(LED_VERMELHO, OUTPUT);
  pinMode(LED_VERDE, OUTPUT);

  // Inicializa o sensor de temperatura DS18B20
  sensorTemp.begin();
  // Inicializa a comunicação I2C: SDA = 21 e SCL = 22
  Wire.begin(21, 22);

  // Tenta inicializar o OLED no endereço I2C 0x3C
  // O operador ! verifica se a inicialização falhou
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("Erro ao inicializar OLED!");

  } else {

    // Limpa a tela e configura a aparência do texto
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    // Escreve WATER na posição X=10, Y=10
    display.setCursor(10, 10);
    display.println("WATER");

    // Escreve MONITOR na posição X=10, Y=35
    display.setCursor(10, 35);
    display.println("MONITOR");

    // Envia o conteúdo para a tela
    display.display();

    // Mantém a tela inicial por 1,5 segundo
    delay(1500);
  }
}


// =====================================================
// LOOP - EXECUTADO CONTINUAMENTE PELO ESP32
// =====================================================

void loop(void) {

  // ===================================================
  // 1. MEDIÇÃO DO NÍVEL DA ÁGUA
  // ===================================================

  // Obtém a distância entre o sensor e a superfície da água
  float distancia = medir_distancia();

  // Inicializa o nível da água em 0%
  int nivel = 0;
  // Verifica se a distância é válida (não negativa)
  // bool armazena true (verdadeiro) ou false (falso)
  bool sensorNivelOK = (distancia >= 0.0f);

  // Executa o cálculo apenas se o sensor respondeu corretamente
  if (sensorNivelOK) {

    // Calcula a altura ocupada pela água
    float altura_agua = ALTURA_CAIXA - distancia;

    // Limita a altura entre 0 e 100 cm para evitar valores inválidos
    altura_agua = constrain(
      altura_agua,
      0.0f,
      ALTURA_CAIXA
    );

    // Converte a altura da água em porcentagem
    // Exemplo: (70 / 100) * 100 = 70%
    // (int) converte o resultado para número inteiro
    nivel = (int)(
      (altura_agua / ALTURA_CAIXA) * 100.0f
    );
  }


  // ===================================================
  // 2. LEITURA DA TEMPERATURA
  // ===================================================
  // Solicita ao DS18B20 uma nova medição de temperatura
  sensorTemp.requestTemperatures();

  // Lê a temperatura em °C do primeiro sensor encontrado (índice 0)
  float temperatura = sensorTemp.getTempCByIndex(0);


  // ===================================================
  // 3. SIMULAÇÃO DOS PARÂMETROS DE QUALIDADE
  // ===================================================

  // Cada potenciometro e lido separadamente pelo ADC do ESP32 (0 a 4095)
  int leitura_ph = analogRead(PIN_POT_PH);
  int leitura_turbidez = analogRead(PIN_POT_TURBIDEZ);
  int leitura_cloro = analogRead(PIN_POT_CLORO);

  // Cada leitura e normalizada independentemente para a escala 0,0 a 1,0
  float pot_ph = (float)leitura_ph / 4095.0f;
  float pot_turbidez = (float)leitura_turbidez / 4095.0f;
  float pot_cloro = (float)leitura_cloro / 4095.0f;

  // POTENCIOMETRO 1 - pH
  // Simula o pH entre 4,0 e 10,0; no centro, o pH e aproximadamente 7,0
  float ph = 4.0f + pot_ph * 6.0f;

  // POTENCIOMETRO 2 - TURBIDEZ
  // Escala linear de 0 a 60 NTU. Diminua a leitura para reduzir a turbidez.
  int turbidez = (int)(pot_turbidez * 60.0f);

  // POTENCIOMETRO 3 - CLORO
  // Simula cloro residual livre de 0 a 3,0 mg/L
  // No centro e aproximadamente 1,5 mg/L
  float cloro = pot_cloro * 3.0f;


  // ===================================================
  // 4. VERIFICAÇÃO INDIVIDUAL DOS PARÂMETROS
  // ===================================================

  // Verifica se o sensor funciona E o nível é pelo menos 40%
  // && significa E lógico: ambas as condições precisam ser verdadeiras
  bool nivelOK =
    sensorNivelOK &&
    nivel >= NIVEL_MIN;

  // Temperatura deve estar entre 18 °C e 30 °C
  bool temperaturaOK =
    temperatura >= TEMP_MIN &&
    temperatura <= TEMP_MAX;

  // pH deve estar entre 6,5 e 8,5
  bool phOK =
    ph >= PH_MIN &&
    ph <= PH_MAX;

  // Turbidez deve ser menor ou igual a 5 NTU
  bool turbidezOK =
    turbidez <= TURBIDEZ_MAX;

  // Cloro residual livre deve estar entre 0,2 e 2,0 mg/L
  bool cloroOK =
    cloro >= CLORO_MIN &&
    cloro <= CLORO_MAX;


  // ===================================================
  // 5. DEFINIÇÃO DO STATUS GERAL E CONTROLE DOS LEDs
  // ===================================================
  // Verifica se TODOS os parâmetros estão adequados
  // Se apenas um for false, tudoOK também será false
  bool tudoOK =
    nivelOK &&
    temperaturaOK &&
    phOK &&
    turbidezOK &&
    cloroOK;

  // Ponteiro que armazenará o texto do status: NORMAL ou CRITICO
  const char *status;

  if (tudoOK) {

    // Todos os parâmetros estão dentro dos limites da simulação
    status = "NORMAL";
    digitalWrite(LED_VERDE, HIGH);     // Acende o LED verde
    digitalWrite(LED_VERMELHO, LOW);   // Apaga o LED vermelho
  } else {

    // Pelo menos um parâmetro está fora dos limites
    status = "CRITICO";

    digitalWrite(LED_VERDE, LOW);      // Apaga o LED verde
    digitalWrite(LED_VERMELHO, HIGH);  // Acende o LED vermelho
  }


  // ===================================================
  // 6. EXIBIÇÃO DAS INFORMAÇÕES NO MONITOR SERIAL
  // ===================================================

  // Imprime todos os valores em uma única linha
  // %d = inteiro | %.1f = decimal com 1 casa | %s = texto
  // %% imprime o símbolo % e \n pula para a próxima linha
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
  // Se existir algum parâmetro incorreto, mostra qual é
  // ! significa NÃO lógico, invertendo true e false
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


  // ===================================================
  // 7. ATUALIZAÇÃO DO DISPLAY OLED
  // ===================================================

  // Limpa o conteúdo anterior para desenhar os novos valores
  display.clearDisplay();

  // Configura o tamanho e a cor dos textos
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Posiciona o cursor e mostra o nível e a temperatura
  display.setCursor(0, 0);
  display.printf(
    "NIVEL:%d%% TEMP:%.1fC",
    nivel,
    temperatura
  );

  // Desenha uma linha horizontal abaixo do cabeçalho
  // Parâmetros: X inicial, Y inicial, X final, Y final, cor
  display.drawLine(
    0, 10, 127, 10, SSD1306_WHITE
  );

  // Exibe o pH na posição X=0, Y=14
  display.setCursor(0, 14);
  display.printf("pH: %.1f", ph);

  // Exibe a turbidez na posição X=0, Y=25
  display.setCursor(0, 25);
  display.printf("Turbidez: %d NTU", turbidez);

  // Exibe o cloro na posição X=0, Y=36
  display.setCursor(0, 36);
  display.printf("Cloro: %.1f mg/L", cloro);

  // Exibe o status geral na posição X=0, Y=47
  display.setCursor(0, 47);
  display.printf("STATUS: %s", status);

  // Calcula o comprimento da barra de nível proporcional a 124 pixels
  // Exemplo: 50% = 62 pixels preenchidos
  int larguraBarra = (nivel * 124) / 100;

  // Desenha o contorno da barra na parte inferior do display
  // Parâmetros: X, Y, largura, altura e cor
  display.drawRect(
    0, 57, 128, 7, SSD1306_WHITE
  );

  // Preenche a barra somente quando o nível é maior que zero
  if (larguraBarra > 0) {

    display.fillRect(
      2, 59, larguraBarra, 3, SSD1306_WHITE
    );
  }

  // Envia o conteúdo preparado para a tela física do OLED
  display.display();

  // Aguarda 1 segundo antes da próxima execução do loop
  delay(1000);
}