#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_VL53L0X.h>
#include <BluetoothSerial.h>
#include <driver/i2s.h>
#include "config.h"

// BLOCO 1: CONFIGURAÇÃO E OBJETOS GLOBAIS

// Instâncias dos periféricos principais
Adafruit_VL53L0X lox = Adafruit_VL53L0X(); 
BluetoothSerial SerialBT;                 

// Variáveis de Estado e Calibração
float distanciaPisoCalibrada = 0.0;        
bool sensorToFOk = false;
bool sensorUltraOk = false;

// Controle de tempo para os bipes não ficarem contínuos/travados
unsigned long ultimoTempoBipe = 0;
int intervaloBipeMs = 1000; // Intervalo dinâmico baseado na proximidade

// Configuração do driver de áudio I2S para o amplificador MAX98357A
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

// FUNÇÕES AUXILIARES DE SUPORTE E ÁUDIO
// Emite um tom sonoro de inicialização ou bipe tátil via I2S (Condução Óssea)
void emitirTomI2S(int frequenciaMs, int duracaoMs) {
    size_t bytesWritten;
    int16_t buffer[128];
    
    for (int i = 0; i < 128; i++) {
        buffer[i] = (sin(i * 0.2) * 5000); 
    }

    unsigned long inicio = millis();
    while (millis() - inicio < duracaoMs) {
        i2s_write(I2S_NUM_0, buffer, sizeof(buffer), &bytesWritten, portMAX_DELAY);
    }
}

// Emite um bipe físico de emergência no Buzzer (ativo em LOW) com controle de não-bloqueio
void acionarBuzzerEmergencia(int duracaoMs) {
    digitalWrite(PIN_BUZZER, LOW);  // Liga o buzzer
    delay(duracaoMs);
    digitalWrite(PIN_BUZZER, HIGH); // Desliga o buzzer
}

// Mede a distância do sensor ultrassônico (HC-SR04) em centímetros com timeout de segurança
float lerUltrassonicoCm() {
    digitalWrite(PIN_TRIG_ULTRA, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_TRIG_ULTRA, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG_ULTRA, LOW);

    // Timeout de 30ms para evitar travamento do ciclo
    long duracao = pulseIn(PIN_ECHO_ULTRA, HIGH, 30000);
    if (duracao == 0) return -1.0; 

    return (duracao * 0.0343) / 2.0;
}

// BLOCO 2: INICIALIZAÇÃO E SETUP DO HARDWARE
void setup() {
    // Inicialização da porta Serial para monitoramento na bancada
    Serial.begin(SERIAL_BAUD_RATE);
    delay(1000);

    Serial.println("\n========================================");
    Serial.println("   VISIONFLOW - INICIALIZANDO SISTEMA   ");
    Serial.println("========================================");

    // Configuração do pino do Buzzer (Ativo em nível baixo/LOW)
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, HIGH); // Garante que inicia desligado

    // Configuração dos pinos do Sensor Ultrassônico
    pinMode(PIN_TRIG_ULTRA, OUTPUT);
    pinMode(PIN_ECHO_ULTRA, INPUT);

    // Inicialização do Barramento I2C e Sensor Laser ToF
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Serial.print("[INIT] Verificando Sensor Laser ToF (VL53L0X)... ");
    if (!lox.begin()) {
        Serial.println("FALHA! Verifique as conexões I2C.");
        sensorToFOk = false;
    } else {
        Serial.println("OK!");
        sensorToFOk = true;
    }

    // Validação inicial do Sensor Ultrassônico
    Serial.print("[INIT] Verificando Sensor Ultrassônico (HC-SR04)... ");
    float testeEco = lerUltrassonicoCm();
    if (testeEco < 0) {
        Serial.println("AVISO: Sem eco inicial (Verifique o divisor resistivo no GPIO 32).");
        sensorUltraOk = false;
    } else {
        Serial.println("OK!");
        sensorUltraOk = true;
    }

    // Inicialização do Subsistema de Áudio I2S (MAX98357A)
    Serial.print("[INIT] Configurando Driver de Áudio I2S... ");
    i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_NUM_0, &pin_config);
    Serial.println("OK! (SD isolado para Mono Mix)");

    // Inicialização do Bluetooth (BLE / SerialBT) para pareamento com o App
    Serial.print("[INIT] Iniciando Bluetooth: ");
    Serial.println(BLE_DEVICE_NAME);
    SerialBT.begin(BLE_DEVICE_NAME);

    // Calibração rápida da baseline de distância do piso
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
            Serial.printf("[CALIBRAÇÃO] Sucesso! Baseline do solo: %.2f cm\n", distanciaPisoCalibrada);
        }
    }

    // Sinal físico de conclusão do boot (Buzzer rápido + Tom I2S)
    acionarBuzzerEmergencia(80);
    emitirTomI2S(800, 150);

    Serial.println("\n[SISTEMA PRONTO] VisionFlow em execução contínua (Buzzer silencioso sem obstáculos).\n");
}

// BLOCO 3: EXECUÇÃO CONTÍNUA (Loop Principal)
void loop() {
    bool obstaculoDetectado = false;
    int duracaoBipe = 40; // Duração padrão curta para o bipe

    // 1. Leitura do Sensor Laser ToF (Obstáculos frontais)
    if (sensorToFOk) {
        VL53L0X_RangingMeasurementData_t medidaToF;
        lox.rangingTest(&medidaToF, false);
        
        if (medidaToF.RangeStatus != 4) {
            float distanciaFrontalMm = medidaToF.RangeMilliMeter;

            // Só ativa se estiver dentro do limite crítico configurado
            if (distanciaFrontalMm < DIST_CRITICA_FRONTAL_MM && distanciaFrontalMm > 20) {
                Serial.printf("[ALERTA FRONTAL] Perigo iminente a %.0f mm!\n", distanciaFrontalMm);
                obstaculoDetectado = true;
                
                // Ritmo dinâmico: quanto mais perto, mais rápido o bipe toca
                // Se estiver muito perto (< 200mm), bipe mais longo/constante
                if (distanciaFrontalMm < 200) {
                    intervaloBipeMs = 100; // Super rápido
                    duracaoBipe = 70;
                } else {
                    // Mapeia a distância para um intervalo de 150ms a 600ms
                    intervaloBipeMs = map(distanciaFrontalMm, 200, DIST_CRITICA_FRONTAL_MM, 150, 600);
                }
            }
        }
    }

    // 2. Leitura do Sensor Ultrassônico (Detecção de desníveis / solo - caso não haja alerta frontal)
    if (!obstaculoDetectado && sensorUltraOk) {
        float distanciaPisoAtual = lerUltrassonicoCm();
        if (distanciaPisoAtual > 0 && abs(distanciaPisoAtual - distanciaPisoCalibrada) > DELTA_BURACO_CHAO_CM) {
            Serial.printf("[ALERTA PISO] Desnível/Degrau detectado! Medido: %.1f cm (Baseline: %.1f cm)\n", 
                          distanciaPisoAtual, distanciaPisoCalibrada);
            obstaculoDetectado = true;
            intervaloBipeMs = 300; // Ritmo fixo moderado para desnível de chão
            duracaoBipe = 60;
        }
    }

    // 3. Controle inteligente do Buzzer (Dispara apenas no ritmo correto se houver obstáculo)
    if (obstaculoDetectado) {
        unsigned long tempoAtual = millis();
        if (tempoAtual - ultimoTempoBipe >= intervaloBipeMs) {
            ultimoTempoBipe = tempoAtual;
            acionarBuzzerEmergencia(duracaoBipe);
        }
    } else {
        // Se NÃO há nenhum obstáculo ou desnível, assegura que o buzzer fica desligado
        digitalWrite(PIN_BUZZER, HIGH);
    }

    // 4. Gerenciamento de Comunicação Bluetooth (Recepção de objetos identificados pelo App)
    if (SerialBT.available()) {
        String objetoIdentificado = SerialBT.readStringUntil('\n');
        objetoIdentificado.trim();

        if (objetoIdentificado.length() > 0) {
            Serial.printf("[IA APP] Objeto recebido via Bluetooth: %s\n", objetoIdentificado.c_str());
            Serial.println("[ÁUDIO] Transmitindo via condução óssea: Alerta de objeto próximo.");
            emitirTomI2S(1000, 200);
            SerialBT.printf("VisionFlow: Alerta de '%s' reproduzido com sucesso.\n", objetoIdentificado.c_str());
        }
    }

    // Pequena pausa para estabilidade do ciclo de sensoriamento
    delay(50);
}