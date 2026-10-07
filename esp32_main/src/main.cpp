#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_VL53L0X.h>
#include <BluetoothSerial.h>
#include <driver/i2s.h>
#include "config.h"

// BLOCO 1: CONFIGURAÇÃO E OBJETOS GLOBAIS
Adafruit_VL53L0X lox = Adafruit_VL53L0X(); 
BluetoothSerial SerialBT;                 

// Variáveis de Estado do Sistema
float distanciaPisoCalibrada = 0.0;        
bool sensorToFOk = false;
bool sensorUltraOk = false;

// Configuração de áudio I2S
const i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false
};

const i2s_pin_config_t pin_config = {
    .bck_io_num = PIN_I2S_BCLK,
    .ws_io_num = PIN_I2S_LRC,
    .data_out_num = PIN_I2S_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
};

// FUNÇÕES AUXILIARES DE SUPORTE
// Emite um tom sonoro rápido de teste no MAX98357A
void emitirTomTesteI2S() {
    size_t bytesWritten;
    int16_t buffer[256];
    for (int i = 0; i < 256; i++) {
        buffer[i] = (sin(i * 0.1) * 4000); 
    }
    for (int j = 0; j < 5; j++) {
        i2s_write(I2S_NUM_0, buffer, sizeof(buffer), &bytesWritten, portMAX_DELAY);
    }
}

// Mede a distância do sensor ultrassônico (HC-SR04) em centímetros
float lerUltrassonicoCm() {
    digitalWrite(PIN_TRIG_ULTRA, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_TRIG_ULTRA, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG_ULTRA, LOW);

    long duracao = pulseIn(PIN_ECHO_ULTRA, HIGH, 30000);
    if (duracao == 0) return -1.0; 

    return (duracao * 0.0343) / 2.0;
}

// Limpa o buffer de entrada da serial
void limparBufferSerial() {
    while (Serial.available() > 0) {
        Serial.read();
    }
}

// BLOCO 2: ROTINA DE TESTES E DIAGNÓSTICO
void executarRotinaDeTestes() {
    Serial.println("\n========================================");
    Serial.println("  [DIAGNÓSTICO] Verificando Periféricos  ");
    Serial.println("========================================");

    // 1. Teste do Sensor Laser ToF
    Serial.print("[TESTE 1/4] Sensor Laser ToF (VL53L0X)... ");
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    if (!lox.begin()) {
        Serial.println("FALHA (Verifique conexões I2C ou lente).");
        sensorToFOk = false;
    } else {
        Serial.println("OK!");
        sensorToFOk = true;
    }

    // 2. Teste do Sensor Ultrassônico
    Serial.print("[TESTE 2/4] Sensor Ultrassônico (HC-SR04)... ");
    pinMode(PIN_TRIG_ULTRA, OUTPUT);
    pinMode(PIN_ECHO_ULTRA, INPUT);
    
    float leituraTeste = lerUltrassonicoCm();
    if (leituraTeste < 0) {
        Serial.println("FALHA/SEM ECO (Verifique o pino ECHO no GPIO 32 e o jumper de 5V).");
        sensorUltraOk = false;
    } else {
        Serial.println("OK!");
        sensorUltraOk = true;
    }

    // 3. Teste do Sistema de Áudio I2S
    Serial.print("[TESTE 3/4] Amplificador I2S (MAX98357A)... ");
    i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_NUM_0, &pin_config);
    emitirTomTesteI2S();
    Serial.println("OK! (Driver inicializado)");

    // 4. Inicialização do Bluetooth
    Serial.print("[TESTE 4/4] Bluetooth (BLE/SerialBT)... ");
    SerialBT.begin(BLE_DEVICE_NAME);
    Serial.println("OK! Nome: " + String(BLE_DEVICE_NAME));

    // Calibração rápida do piso se o ultrassônico estiver respondendo
    if (sensorUltraOk) {
        Serial.println("[CALIBRAÇÃO] Obtendo baseline inicial do piso...");
        float soma = 0;
        int validas = 0;
        for (int i = 0; i < 3; i++) {
            float m = lerUltrassonicoCm();
            if (m > 0) { soma += m; validas++; }
            delay(50);
        }
        if (validas > 0) {
            distanciaPisoCalibrada = soma / validas;
            Serial.printf("[CALIBRAÇÃO] Sucesso! Baseline do piso: %.2f cm\n", distanciaPisoCalibrada);
        }
    }

    Serial.println("\n----------------------------------------");
    Serial.println("Deseja repetir os testes ou prosseguir?");
    Serial.println("[R] Repetir Testes");
    Serial.println("[Qualquer outra tecla] Ir para o Menu Principal");
    Serial.println("----------------------------------------");

    while (Serial.available() == 0) {
        delay(50);
    }

    char opcao = Serial.read();
    limparBufferSerial();

    if (opcao == 'R' || opcao == 'r') {
        executarRotinaDeTestes();
    }
}

// BLOCO 3: MENUS INTERATIVOS E EXECUÇÃO
void exibirMenuPrincipal() {
    Serial.println("\n========================================");
    Serial.println("         VISIONFLOW - MENU PRINCIPAL    ");
    Serial.println("========================================");
    Serial.println("1. Sensor Ultrassônico (Ver leituras do piso)");
    Serial.println("2. Sensor Laser ToF (Ver obstáculos frontais)");
    Serial.println("3. Bluetooth / BLE (Status e conexões)");
    Serial.println("4. Modo de Monitoramento Contínuo (Alertas)");
    Serial.println("5. Refazer Testes e Diagnóstico");
    Serial.println("----------------------------------------");
    Serial.println("Digite o número da opção desejada:");
}

// Submenu com janela de 10 segundos para o Ultrassônico
void testarUltrassonicoInterativo() {
    Serial.println("\n--- MODO: Sensor Ultrassônico (Piso) ---");
    Serial.println("Exibindo leituras por 10 segundos...");
    Serial.println("Pressione qualquer tecla a qualquer momento para voltar ao menu.\n");

    unsigned long inicioTempo = millis();
    while (millis() - inicioTempo < 10000) {
        if (Serial.available()) {
            limparBufferSerial();
            break;
        }

        float distancia = lerUltrassonicoCm();
        if (distancia > 0) {
            Serial.printf("Distância do piso: %.1f cm (Baseline: %.1f cm)\n", distancia, distanciaPisoCalibrada);
        } else {
            Serial.println("Leitura falhou (Sem eco ou fora de alcance).");
        }
        delay(1000);
    }
    Serial.println("--- Fim da visualização do Ultrassônico ---\n");
}

// Submenu com janela de 10 segundos para o Laser ToF
void testarLaserToFInterativo() {
    Serial.println("\n--- MODO: Sensor Laser ToF (Frontal) ---");
    Serial.println("Exibindo leituras por 10 segundos...");
    Serial.println("Pressione qualquer tecla a qualquer momento para voltar ao menu.\n");

    if (!sensorToFOk) {
        Serial.println("AVISO: O sensor ToF foi marcado como com falha na inicialização.");
        Serial.println("Tentando re-inicializar o barramento I2C agora...");
        Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
        sensorToFOk = lox.begin();
    }

    unsigned long inicioTempo = millis();
    while (millis() - inicioTempo < 10000) {
        if (Serial.available()) {
            limparBufferSerial();
            break;
        }

        if (!sensorToFOk) {
            Serial.println("Sensor ToF indisponível no momento.");
            delay(2000);
            break;
        }

        VL53L0X_RangingMeasurementData_t medidaToF;
        lox.rangingTest(&medidaToF, false);
        
        if (medidaToF.RangeStatus != 4) {
            Serial.printf("Distância frontal (Laser): %u mm\n", medidaToF.RangeMilliMeter);
        } else {
            Serial.println("Fora de alcance ou leitura inválida.");
        }
        delay(1000);
    }
    Serial.println("--- Fim da visualização do Laser ToF ---\n");
}

// Submenu de Bluetooth
void menuBluetoothInterativo() {
    Serial.println("\n--- MODO: Bluetooth / BLE ---");
    Serial.printf("Nome do dispositivo: %s\n", BLE_DEVICE_NAME);
    Serial.println("Status: Aguardando conexões de aplicativo...");
    Serial.println("Enviando mensagem de teste via Bluetooth...");
    
    SerialBT.println("VisionFlow conectado e aguardando comandos.");

    unsigned long inicioTempo = millis();
    while (millis() - inicioTempo < 10000) {
        if (Serial.available()) {
            limparBufferSerial();
            break;
        }

        if (SerialBT.available()) {
            String msg = SerialBT.readStringUntil('\n');
            msg.trim();
            Serial.printf("[BLE Recebido]: %s\n", msg.c_str());
            SerialBT.printf("ECO: %s\n", msg.c_str());
        }
        delay(200);
    }
    Serial.println("--- Saindo do menu Bluetooth ---\n");
}

// Modo de Monitoramento Contínuo com opção de parada de 10s ou tecla
void modoMonitoramentoContinuo() {
    Serial.println("\n--- MODO: Monitoramento Contínuo de Alertas ---");
    Serial.println("O sistema checará obstáculos e piso ativamente.");
    Serial.println("Pressione qualquer tecla para retornar ao menu principal.\n");

    unsigned long inicioTempo = millis();
    while (millis() - inicioTempo < 10000) {
        if (Serial.available()) {
            limparBufferSerial();
            break;
        }

        // Leitura Frontal (se OK)
        if (sensorToFOk) {
            VL53L0X_RangingMeasurementData_t medidaToF;
            lox.rangingTest(&medidaToF, false);
            if (medidaToF.RangeStatus != 4 && medidaToF.RangeMilliMeter < DIST_CRITICA_FRONTAL_MM) {
                Serial.printf("[ALERTA CRÍTICO] Obstáculo frontal a %u mm!\n", medidaToF.RangeMilliMeter);
                emitirTomTesteI2S();
            }
        }

        // Leitura do Piso (se OK)
        if (sensorUltraOk) {
            float pisoAtual = lerUltrassonicoCm();
            if (pisoAtual > 0 && abs(pisoAtual - distanciaPisoCalibrada) > DELTA_BURACO_CHAO_CM) {
                Serial.printf("[ALERTA PISO] Desnível detectado! Medido: %.1f cm\n", pisoAtual);
            }
        }

        delay(500);
    }
    Serial.println("--- Fim do monitoramento contínuo ---\n");
}

// SETUP E LOOP PRINCIPAL
void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    delay(1000);

    // Configuração do Buzzer
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, HIGH); // Desligado (Ativo em LOW)

    // Pergunta inicial antes de qualquer coisa (Dá tempo para checar cabos/jumpers)
    Serial.println("\n========================================");
    Serial.println("   VISIONFLOW - PRONTO PARA INICIAR     ");
    Serial.println("========================================");
    Serial.println("Conecte os cabos/jumper de 5V necessários.");
    Serial.println("Pressione 'S' e Enter quando estiver pronto para começar...");
    
    while (true) {
        if (Serial.available()) {
            char c = Serial.read();
            if (c == 'S' || c == 's') {
                limparBufferSerial();
                break;
            }
        }
        delay(100);
    }

    // Executa os testes iniciais
    executarRotinaDeTestes();
}

void loop() {
    // Exibe o menu interativo e aguarda escolha
    exibirMenuPrincipal();

    while (Serial.available() == 0) {
        delay(100);
    }

    char escolha = Serial.read();
    limparBufferSerial();

    switch (escolha) {
        case '1':
            testarUltrassonicoInterativo();
            break;
        case '2':
            testarLaserToFInterativo();
            break;
        case '3':
            menuBluetoothInterativo();
            break;
        case '4':
            modoMonitoramentoContinuo();
            break;
        case '5':
            executarRotinaDeTestes();
            break;
        default:
            Serial.println("\nOpção inválida! Escolha um número de 1 a 5.");
            delay(1000);
            break;
    }
}