# 👓 VisionFlow — Óculos Inteligentes de Auxílio à Mobilidade para Deficientes Visuais

[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange.svg)](https://platformio.org/)
[![C++](https://img.shields.io/badge/Language-C++-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B)
[![Version](https://img.shields.io/badge/Version-v1.0.0--release-success.svg)](https://github.com/evertonrafaelumbelino/visionflow-hardware)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

> *"Transformando percepção visual em feedback tátil e sonoro para promover independência, segurança e inclusão."*

## 🚀 Sobre o Projeto (O Problema e a Solução)

A deficiência visual severa impacta diretamente a autonomia de milhões de pessoas, tornando a locomoção urbana e a identificação de obstáculos em ambientes desconhecidos (especialmente obstáculos na altura do tronco, cabeça e desníveis no chão) tarefas diárias desafiadoras e estressantes. 

O **VisionFlow** surge como uma solução de tecnologia assistiva de baixo custo e alta eficiência. Trata-se de um par de óculos inteligentes que atua como um "segundo par de olhos" para o usuário. O sistema mapeia o ambiente frontal e o relevo do solo em tempo real através de sensores avançados (Laser ToF e Ultrassônico), processando as informações e convertendo-as em alertas sonoros claros via condução óssea/amplificador digital e feedback tátil por buzzer, permitindo que o usuário desvie de perigos iminentes com total naturalidade.

---

## ⚡ Funcionalidades Principais (Features) — v1.0.0 (Release Oficial)

* **Sistema de Alerta Dinâmico e Não-Bloqueante:** Monitoramento ativo sem travamentos, com ritmo de bipes proporcional à proximidade do obstáculo (quanto mais perto, mais rápido o alerta). Se o caminho estiver livre, o sistema permanece completamente silencioso.
* **Segurança Elétrica Otimizada (Divisor Resistivo):** Interface segura entre o sensor ultrassônico HC-SR04 e o ESP32 utilizando rede de resistores em série, protegendo a porta lógica contra sobretensões de 5V.
* **Detecção de Obstáculos Frontais:** Varredura contínua de alta precisão utilizando sensor Laser ToF (VL53L0X) via barramento I2C.
* **Monitoramento de Relevo e Chão:** Identificação de desníveis, degraus e buracos inferiores através de sensor ultrassônico calibrado por baseline de piso.
* **Sistema Sonoro Integrado:** Emissão de tons direcionados por áudio digital I2S (Módulo MAX98357A) para transdutores de condução óssea e buzzer ativo.
* **Conectividade Sem Fio:** Pilha Bluetooth integrada para recepção bidirecional de dados de objetos identificados por Inteligência Artificial no aplicativo mobile.
* **Arquitetura Modular:** Divisão de processamento centralizada no ESP32 Principal com parâmetros organizados em `config.h`.

---

## 🛠️ Arquitetura do Sistema e Componentes (Hardware e Software)

### Hardware
O protótipo físico foi construído utilizando componentes compactos e de baixo consumo energético acoplados à estrutura dos óculos:

| Componente | Função Principal | Pinos de Conexão (Versão 1.0.0) |
| :--- | :--- | :--- |
| **ESP32-32U / WROOM** | Microcontrolador Principal | Central de processamento |
| **Sensor Laser ToF (VL53L0X)** | Medição precisa de obstáculos frontais | Barramento I2C (`SDA: 21`, `SCL: 22`) |
| **Sensor Ultrassônico (HC-SR04)** | Detecção de solo e desníveis | `Trig: 27`, `Echo: 32` (Com divisor resistivo de proteção) |
| **Módulo Amplificador I2S (MAX98357A)**| Conversão e amplificação de áudio digital | `BCLK: 26`, `LRC: 25`, `DOUT: 33` (SD isolado para Mono) |
| **Buzzer Ativo** | Alertas táteis/sonoros de emergência | `GPIO 12` (Ativo em nível baixo/LOW) |

### Software e Organização do Repositório
O projeto utiliza o **PlatformIO** para gerenciamento de dependências e compilação, estruturado em módulos:

```text
visionflow-hardware/
│
├── esp32_cam/             # Módulo de Câmera e Visão Computacional (Streaming MJPEG)
│   ├── include/           # Cabeçalhos de configuração (config_cam.h)
│   └── src/               # Código principal (main.cpp)
│
└── esp32_main/            # Módulo Principal (Sensores, Áudio I2S, BLE)
    ├── include/           # Cabeçalhos de pinagem e constantes (config.h)
    └── src/               # Firmware operacional otimizado v1.0.0 (main.cpp)

## ⚙️ Configuração e Instalação (Como Replicar)
Para compilar e enviar o firmware para os microcontroladores, certifique-se de possuir os seguintes pré-requisitos instalados:

- Visual Studio Code
- Extensão PlatformIO IDE instalada no VS Code.

### Passos para clonar e compilar:
1. Clone este repositório em sua máquina local:

```bash
git clone https://github.com/evertonrafaelumbelino/visionflow-hardware.git
```
2. Abra a pasta *visionflow-hardware* no Visual Studio Code.

3. Conecte o ESP32 Principal via cabo USB ao computador (Dica: certifique-se de isolar a alimentação externa de 5V durante o processo de gravação via USB).

4. Navegue até a pasta correspondente ao projeto (esp32_main) e utilize o PlatformIO para compilar e fazer o upload do código:

O PlatformIO gerencia automaticamente as bibliotecas (Adafruit_VL53L0X, driver I2S, etc.)

## 🚀 Como Executar (Modo de Uso)
Alimentação e Inicialização: Conecte o circuito à energia. Ao iniciar, o sistema exibirá uma tela de prontidão.

Confirmação de Boot: Pressione 'S' no Monitor Serial para liberar a inicialização dos componentes quando os cabos estiverem prontos.

Monitor Serial: Abra o Monitor Serial configurado na taxa de transmissão:
```Plaintext
Baud Rate: 115200
```

Menu Interativo Principal: Após a rotina de diagnóstico inicial, o sistema apresentará um menu numerado para o seu controle total:

1. Sensor Ultrassônico: Visualiza as leituras e o desnível do piso por 10 segundos.

2. Sensor Laser ToF: Verifica as distâncias frontais com proteção contra travamentos de sensores com falha.

3. Bluetooth / BLE: Testa a conexão sem fio e o recebimento de mensagens do aplicativo.

4. Monitoramento Contínuo: Ativa a varredura ativa de alertas de perigo.

5. Refazer Testes: Retorna à rotina de diagnóstico inicial de hardware.

## 📊 Demonstração e Resultados (Dados da Feira)
- Validação de Bancada: Os testes práticos comprovaram excelente estabilidade no sistema de áudio digital I2S (sem interferências ou ruídos) e resposta linear e precisa do sensor ultrassônico na detecção de solo.

- Estabilidade de Software: A introdução do menu interativo e das janelas de tempo eliminou travamentos em bancada causados por falhas físicas em sensores individuais, permitindo testes parciais seguros.

- Fotos do Protótipo / Estação de Teste:
(Insira aqui fotos dos óculos montados, do circuito impresso/protoboard ou da equipe apresentando na feira)

## 📄 Licença

Este projeto é um trabalho acadêmico desenvolvido no âmbito da Robótica do **Colégio Estadual David Carneiro**, distribuído sob a licença [MIT](LICENSE).

## 👥 Equipe e Contexto Acadêmico

Este projeto está em desenvolvimento para apresentação na **GeniusCon 2026** por uma equipe de robótica do Colégio Estadual David Carneiro (Guapirama - PR).

**Estudantes:**
- [Everton Rafael Umbelino dos Santos](https://github.com/evertonrafaelumbelino)
- Karolaine Ribeiro de Brito
- Gabriel Rodrigues Silva de Souza
- Ana Clara do Prado Eggeia

**Professora orientadora:**
- [Ana Crispim de Sousa Castro](https://github.com/AnaCrispim)