# HydroSense — Sistema de Monitoramento Hídrico

## Sobre o projeto

O **HydroSense** é um protótipo de sistema embarcado desenvolvido em C++ com o microcontrolador ESP32 para automatizar o monitoramento do nível e de parâmetros relacionados à qualidade da água em caixas-d’água.

O sistema integra sensores, entradas analógicas e dispositivos de saída para acompanhar continuamente cinco parâmetros: nível da água, temperatura, pH, turbidez e cloro residual livre. As informações são processadas pelo ESP32 e apresentadas em um display OLED e no monitor serial, com alertas visuais por LEDs.

O projeto foi desenvolvido na disciplina de Microcontroladores da Estácio, como atividade de extensão voltada à sustentabilidade hídrica e à automação de reservatórios.

## Objetivos

- Automatizar o acompanhamento das condições da água em reservatórios.
- Reduzir a dependência de inspeções manuais.
- Identificar condições fora dos limites configurados.
- Contribuir para a prevenção de desperdícios e falhas no abastecimento.
- Aplicar conceitos de sistemas embarcados, eletrônica e programação de microcontroladores a uma demanda real.

## Funcionalidades

- Monitoramento do nível da água em porcentagem por meio do HC-SR04.
- Leitura da temperatura em graus Celsius pelo DS18B20.
- Simulação independente de pH, turbidez e cloro por três potenciômetros.
- Classificação automática do estado geral em NORMAL ou CRÍTICO.
- Indicadores luminosos de estado por LEDs verde e vermelho.
- Exibição dos parâmetros em display OLED de 128 × 64 pixels.
- Barra gráfica representando o nível do reservatório.
- Monitor serial com identificação dos parâmetros fora dos limites.
- Detecção de ausência de resposta do sensor ultrassônico.

## Circuito eletrônico

<p align="center">
  <img src="Circuito.png" alt="Circuito do HydroSense no simulador Wokwi" width="650">
</p>

<p align="center"><em>Protótipo digital desenvolvido no simulador Wokwi.</em></p>

### Componentes utilizados

| Componente | Quantidade | Função |
|---|---:|---|
| ESP32 DevKit | 1 | Processamento e controle do sistema |
| HC-SR04 | 1 | Medição da distância até a superfície da água |
| DS18B20 | 1 | Leitura da temperatura |
| Potenciômetros | 3 | Simulação de pH, turbidez e cloro |
| Display OLED SSD1306 | 1 | Exibição dos dados e do status |
| LED verde | 1 | Indicação de estado normal |
| LED vermelho | 1 | Indicação de estado crítico |
| Resistores | 1 | Limitação de corrente dos LEDs |
| Fios de conexão | — | Interligação dos componentes |

## 📊 Parâmetros monitorados

| Parâmetro | Faixa considerada normal pelo firmware |
|---|---|
| Nível da água | 40% a 100% |
| Temperatura | 18 °C a 30 °C |
| pH | 6,5 a 8,5 |
| Turbidez | 0 a 5 NTU |
| Cloro residual livre | 0,2 a 2,0 mg/L |

> As faixas acima são critérios configurados para a simulação. Não constituem uma análise completa de potabilidade da água.

## Funcionamento do sistema

```mermaid
flowchart TD
    A["HC-SR04<br/>Nível da água"]
    B["DS18B20<br/>Temperatura"]
    C["Potenciômetros<br/>pH, turbidez e cloro"]

    A --> D["ESP32"]
    B --> D
    C --> D

    D --> E["Processamento<br/>dos dados"]

    E --> F{"Parâmetros<br/>dentro dos<br/>limites?"}
    E --> G["Display OLED"]
    E --> H["Monitor Serial"]

    F -->|Sim| I["LED verde<br/>NORMAL"]
    F -->|Não| J["LED vermelho<br/>CRÍTICO"]

    style I fill:#166534,color:#fff
    style J fill:#991b1b,color:#fff
```

1. O HC-SR04 mede a distância até a superfície da água. O firmware calcula a porcentagem de preenchimento considerando uma caixa de 100 cm de altura.
2. O DS18B20 fornece a temperatura em graus Celsius.
3. O conversor ADC do ESP32 lê os três potenciômetros em uma escala de 0 a 4095 e converte os valores para as respectivas grandezas simuladas.
4. O firmware compara cada leitura com os limites configurados e determina o estado geral.
5. Os LEDs, o display OLED e o monitor serial são atualizados. O programa aguarda um segundo antes de iniciar um novo ciclo.

### Indicadores de status

| Indicador | Status | Condição |
|---|---|---|
| 🟢 LED verde | NORMAL | Todos os parâmetros estão dentro dos limites |
| 🔴 LED vermelho | CRÍTICO | Pelo menos um parâmetro está fora dos limites ou o sensor de nível não respondeu |

## Tecnologias e bibliotecas

- **C++ / Arduino Framework:** desenvolvimento do firmware.
- **ESP32:** processamento de dados e controle dos periféricos.
- **Wokwi:** simulação e testes do circuito eletrônico.
- **ADC:** leitura das entradas analógicas.
- **I2C:** comunicação com o display OLED.
- **OneWire:** comunicação com o sensor DS18B20.

| Biblioteca | Finalidade |
|---|---|
| `Wire.h` | Comunicação I2C |
| `Adafruit_GFX.h` | Textos e elementos gráficos |
| `Adafruit_SSD1306.h` | Controle do display OLED |
| `OneWire.h` | Comunicação com o DS18B20 |
| `DallasTemperature.h` | Leitura de temperatura |

## Como simular o projeto

1. Acesse o [Wokwi](https://wokwi.com/).
2. Crie um projeto com ESP32 e reproduza o circuito apresentado neste README.
3. Copie o conteúdo de `Hydrosense - versão final.c++` para o arquivo `sketch.ino` do simulador.
4. Adicione as bibliotecas Adafruit GFX, Adafruit SSD1306, OneWire e DallasTemperature pelo gerenciador de bibliotecas.
5. Inicie a simulação e acompanhe as leituras no OLED e no monitor serial (115200 baud).
6. Altere a distância, a temperatura e os três potenciômetros para observar a resposta do sistema.

## Testes e validação

Foram documentados testes individuais e de integração no Wokwi, contemplando:

- [x] Todos os parâmetros dentro dos limites.
- [x] Nível da água abaixo de 40%.
- [x] Temperatura fora da faixa configurada.
- [x] Alterações independentes de pH, turbidez e cloro.
- [x] Múltiplos parâmetros fora dos limites simultaneamente.
- [x] Atualização dos LEDs, display OLED e monitor serial.

A proposta também recebeu avaliação conceitual positiva da instituição escolar parceira. Os testes foram realizados em ambiente simulado, sem implantação física no reservatório.

## Melhorias futuras

- [ ] Construção e validação de um protótipo físico.
- [ ] Substituição dos potenciômetros por sensores específicos de pH, turbidez e cloro.
- [ ] Calibração dos sensores em condições reais.
- [ ] Implementação de monitoramento remoto via Wi-Fi e IoT.
- [ ] Desenvolvimento de dashboard para visualização e histórico de medições.
- [ ] Implementação de notificações automáticas.

## Documentação

O [relatório acadêmico do HydroSense](Relatorio_Hydrosense.pdf) apresenta o diagnóstico da problemática, planejamento, requisitos funcionais, arquitetura, desenvolvimento, testes e avaliação da proposta.

## Equipe de desenvolvimento

- Cauã Ribeiro
- Cristhian Pereira Santana
- Ester da Silva Nascimento
- Gabriel Baptista Moreira dos Santos

