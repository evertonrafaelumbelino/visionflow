# 👓 VisionFlow — Ecossistema Assistivo Inteligente de Auxílio à Mobilidade

[![Version](https://img.shields.io/badge/Hardware-v1.0.0--release-success.svg)](#arquitetura-e-módulos-do-sistema)
[![App Version](https://img.shields.io/badge/App-v0.3.0-blueviolet.svg)](#arquitetura-e-módulos-do-sistema)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange.svg)](https://platformio.org/)
[![Flutter](https://img.shields.io/badge/Flutter-3.5%2B%20%7C%20Dart-02569B.svg)](https://flutter.dev/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

> *"Transformando percepção espacial e visão computacional em feedback tátil e sonoro acessível para promover autonomia, segurança e inclusão."*

## 📋 Visão Geral

O **VisionFlow** é um projeto de pesquisa aplicada e desenvolvimento tecnológico voltado à criação de um ecossistema vestível de tecnologia assistiva de baixo custo para pessoas cegas ou com baixa visão. O sistema atua como um **recurso complementar** à bengala longa e às estratégias tradicionais de orientação e mobilidade, focando especialmente na detecção de obstáculos aéreos (altura do tronco e cabeça), monitoramento de desníveis no solo e percepção espacial ao redor do usuário.

Este repositório centraliza todo o ecossistema do projeto — firmware embarcado, aplicativo móvel, documentação técnica e protocolos de pesquisa científica:

* **Versão 1.0.0 (Consolidada):** Protótipo funcional validado em bancada e apresentado na **GeniusCon 2026**, integrando sensores Laser ToF, ultrassom para relevo, áudio digital I2S por condução óssea/transdutores e comunicação Bluetooth Low Energy (BLE) com aplicativo Flutter.
* **Versão 2.0 (Em Pesquisa e Desenvolvimento):** Evolução acadêmica e arquitetural voltada à investigação de sensoriamento de profundidade multizona, representações espaciais por nuvens de pontos locais (perímetro de segurança reativo), reconhecimento de objetos por IA (YOLOv8) e interfaces de feedback háptico direcional.

## 🗂️ Estrutura do Repositório

```text
visionflow/
├── hardware/                  # Firmware embarcado (ESP32 e ESP32-CAM) — v1.0.0
│   ├── esp32_main/            # Controle de sensores, áudio I2S, BLE e lógica não-bloqueante
│   ├── esp32_cam/             # Captura e streaming MJPEG para visão computacional
│   └── README.md              # Documentação técnica detalhada do hardware
│
├── app/                       # Aplicativo mobile nativo (Flutter / Dart) — v0.3.0
│   ├── lib/                   # Código-fonte organizado em Clean Architecture + BLoC/Cubit
│   ├── test/                  # Testes automatizados de inicialização e interface
│   └── README.md              # Documentação técnica, design system e histórico do app
│
├── docs/                      # Documentação científica, arquitetura e protocolos de pesquisa
│   ├── pesquisa/              # Fundamentação teórica, revisão da literatura e métricas
│   └── arquitetura/           # Diagramas de sistema, pinagem e especificações técnicas
│
├── LICENSE                    # Licença MIT
└── README.md                  # Visão geral do ecossistema VisionFlow (este arquivo)

```

## ⚙️ Arquitetura e Módulos do Sistema

O **VisionFlow** opera de forma modular e distribuída entre o dispositivo vestível na cabeça e o smartphone do usuário:

### 1. Módulo de Hardware (`hardware/`)

Construído sobre microcontroladores **ESP32** com gerenciamento via **PlatformIO** em C++, operando com varredura não-bloqueante (`millis()`) e proteção elétrica por divisor resistivo:

| Componente | Função no Sistema | Interface / Pinos (`v1.0.0`) |
| --- | --- | --- |
| **ESP32-32U / WROOM** | Processamento central, leitura de sensores e comunicação BLE | Núcleo principal |
| **ESP32-CAM** | Captura de frames de vídeo e transmissão sem fio | Streaming MJPEG |
| **Sensor Laser ToF (`VL53L0X`)** | Medição de precisão para obstáculos frontais | I2C (`SDA: 21`, `SCL: 22`) |
| **Sensor Ultrassônico (`HC-SR04`)** | Monitoramento de relevo, degraus e desníveis do solo | `Trig: 27`, `Echo: 32` |
| **Amplificador I2S (`MAX98357A`)** | Saída de áudio digital para condução óssea / transdutores | `BCLK: 26`, `LRC: 25`, `DOUT: 33` |
| **Buzzer Ativo** | Alertas sonoros/táteis imediatos de proximidade | `GPIO 12` |

### 2. Aplicativo Móvel (`app/`)

Desenvolvido em **Flutter** e **Dart** seguindo diretrizes de acessibilidade (**WCAG 2.1 AA**, contraste $\ge 4.5:1$, alvos de toque $\ge 56\text{ dp}$ e suporte a leitores de tela):

1. **Conexão BLE (`flutter_blue_plus`):** Pareamento e comunicação bidirecional de baixa latência com o hardware.
2. **Processamento Visual:** Recepção dos frames da `ESP32-CAM` e redimensionamento para inferência eficiente.
3. **Reconhecimento por IA:** Integração projetada com modelo **YOLOv8 nano** (TensorFlow Lite) para identificação de classes de obstáculos urbanos.
4. **Filtragem Inteligente (Cooldown):** Supressão de alertas redundantes em curto intervalo para evitar fadiga sensorial e sobrecarga cognitiva.
5. **Gestão e Acessibilidade:** Painéis completos de telemetria do dispositivo, bateria, controles de áudio, histórico de uso e seleção de idiomas (`v0.3.0`).

## 🔬 Evolução Científica: VisionFlow 2.0

A frente atual de pesquisa concentra-se em elevar o rigor experimental e a ergonomia do protótipo por meio de:

* **Perímetro de Segurança Espacial:** Investigação de sensores Time-of-Flight multizona (como o `VL53L5CX`) e construção de nuvens de pontos locais ($P_i = (x_i, y_i, z_i)$) para monitoramento perimetral ao redor do usuário.
* **Feedback Háptico Direcional:** Estudo da substituição ou complementação de alertas sonoros por atuadores vibrotáteis distribuídos na estrutura cefálica, preservando a audição ambiental (*ears-free*) e indicando intuitivamente a direção do obstáculo.
* **Validação Técnica Controlada:** Avaliação sistemática de indicadores objetivos — erro absoluto médio ($MAE$), taxa de detecção ($T_D$), ocorrência de falsos alertas, latência ponta a ponta ($L_i$), estabilidade operacional e autonomia energética.
* **Responsabilidade Ética:** Separação estrita entre testes técnicos de bancada e futuras avaliações exploratórias de usabilidade com participantes adultos com deficiência visual, condicionadas à aprovação prévia pelo Comitê de Ética em Pesquisa (CEP) e conformidade com a LGPD.

## 🚀 Como Começar

Cada módulo possui instruções detalhadas em seu próprio diretório, mas o fluxo básico para replicar o ambiente é:

### 1. Clonar o Repositório Unificado

```bash
git clone https://github.com/evertonrafaelumbelino/visionflow.git
cd visionflow

```

### 2. Compilar e Gravar o Firmware (`hardware/`)

* **Pré-requisitos:** Visual Studio Code com a extensão **PlatformIO IDE**.
* Abra a pasta `hardware/esp32_main` (ou `hardware/esp32_cam`) no VS Code, conecte o ESP32 via USB (isolando fontes externas de 5V durante a gravação) e execute o *Upload*.
* Consulte [`hardware/README.md`](https://github.com/evertonrafaelumbelino/visionflow/tree/main/hardware#readme) para detalhes completos de circuito e calibração.

### 3. Executar o Aplicativo Móvel (`app/`)

* **Pré-requisitos:** SDK do **Flutter** (`^3.5.0`) e dispositivo Android com Depuração USB ativada.

```bash
cd app
flutter pub get
flutter run

```

* Consulte [`app/README.md`](https://github.com/evertonrafaelumbelino/visionflow/tree/main/app#readme) para detalhes de arquitetura, pacotes e testes (`flutter analyze` e `flutter test`).

## 📊 Resultados e Status Atual

* **Hardware (`v1.0.0`):** Validado em bancada e apresentado na **GeniusCon 2026**, demonstrando estabilidade no áudio digital I2S, leitura linear do sensor ultrassônico de solo e operação resiliente sem travamentos por meio de varredura não-bloqueante e menu de diagnóstico.
* **Aplicativo (`v0.3.0`):** Interface acessível concluída em 4 abas principais com telas de notificações, configurações, idiomas, controles de áudio, diagnóstico de bateria e calendário de atividades (`0 errors` e `0 warnings` no `flutter analyze`).
* **Pesquisa (`v2.0`):** Estruturação da fundamentação teórica, revisão da literatura em *Electronic Travel Aids (ETAs)* e protocolo metodológico de validação técnica.

## 👥 Equipe e Contexto Institucional

Projeto desenvolvido no âmbito das atividades de Robótica e Iniciação Científica do **Colégio Estadual David Carneiro** (Guapirama - PR), em articulação acadêmica para projetos de pesquisa e desenvolvimento tecnológico.

**Estudantes Pesquisadores:**

* [Everton Rafael Umbelino dos Santos](https://github.com/evertonrafaelumbelino) — Liderança técnica, arquitetura de hardware, firmware e desenvolvimento do aplicativo
* Karolaine Ribeiro de Brito
* Gabriel Rodrigues Silva de Souza
* Ana Clara do Prado Eggeia

**Orientação Docente:**

* [Ana Crispim de Sousa Castro](https://github.com/AnaCrispim)

## 📄 Licença

Este projeto é distribuído sob a licença **MIT**. Consulte o arquivo [LICENSE](LICENSE) para mais informações.