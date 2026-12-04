#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_camera.h>

// BLOCO 1: CONFIGURAÇÕES E PINAGEM (AI-Thinker ESP32-CAM)
// Credenciais da Rede Wi-Fi local ou Ponto de Acesso (AP)
// Na feira, o ESP32-CAM pode operar como Access Point (Roteador Próprio) para o App conectar direto.
const char* WIFI_SSID = "VisionFlow_Cam_AP";
const char* WIFI_PASS = "12345678"; // Mínimo de 8 caracteres para AP Mode

// Mapeamento de Pinos Físicos da Câmera (Placa AI-Thinker OV2640)
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// Instâncias e Objetos Globais
WebServer servidorCam(80); // Servidor web na porta 80 para entrega do stream de vídeo

// FUNÇÕES AUXILIARES DE VÍDEO E STREAM
// Função que inicializa o hardware da câmera OV2640 com parâmetros otimizados para velocidade
bool inicializarCamera() {
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000; // 20MHz para estabilidade de imagem
    config.pixel_format = PIXFORMAT_JPEG; // Formato compactado para envio rápido via Wi-Fi

    // Configuração de resolução otimizada para o modelo de IA do celular (QVGA ou VGA)
    if (psramFound()) {
        config.frame_size = FRAMESIZE_VGA; // 640x480 - Excelente equilíbrio para IA
        config.jpeg_quality = 12;          // Qualidade de compressão (10-63, menor = melhor qualidade)
        config.fb_count = 2;               // Buffer duplo para evitar engasgos no vídeo
    } else {
        config.frame_size = FRAMESIZE_QVGA; // 320x240 caso o módulo não tenha PSRAM
        config.jpeg_quality = 12;
        config.fb_count = 1;
    }

    // Inicializa o driver da câmera
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("FALHA na inicialização da câmera! Erro 0x%x\n", err);
        return false;
    }

    return true;
}

// Manipulador da rota web para o streaming de vídeo contínuo (MJPEG) consumido pelo Aplicativo
void lidarComStreamDeVideo() {
    WiFiClient cliente = servidorCam.client();
    
    // Cabeçalho HTTP exigido para streaming de vídeo Motion JPEG em tempo real
    cliente.println("HTTP/1.1 200 OK");
    cliente.println("Content-Type: multipart/x-mixed-replace; boundary=frame");
    cliente.println();

    while (cliente.connected()) {
        camera_fb_t* fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("[ERRO] Falha ao capturar frame da câmera.");
            break;
        }

        // Envia o cabeçalho de cada imagem individual do stream
        cliente.print("--frame\r\n");
        cliente.println("Content-Type: image/jpeg");
        cliente.printf("Content-Length: %u\r\n\r\n", fb->len);
        
        // Escreve os bytes brutos do JPEG diretamente no socket de rede do app
        cliente.write(fb->buf, fb->len);
        cliente.print("\r\n");

        // Libera o buffer do frame de volta para a câmera
        esp_camera_fb_return(fb);
        
        // Pequeno respiro para estabilizar a banda Wi-Fi
        delay(30); 
    }
}


// BLOCO 2: INICIALIZAÇÃO E SETUP DO ESP32-CAM
void setup() {
    // Inicialização da porta Serial para depuração em bancada
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n========================================");
    Serial.println("   VISIONFLOW - INICIALIZANDO ESP32-CAM ");
    Serial.println("========================================");

    // 1. Inicializa o subsistema de captura de imagem
    Serial.print("[INIT] Configurando sensor de imagem OV2640... ");
    if (inicializarCamera()) {
        Serial.println("OK!");
    } else {
        Serial.println("FALHA! Verifique o módulo e a alimentação.");
    }

    // 2. Configura a rede Wi-Fi em modo Access Point (AP) para conexão direta do App
    Serial.print("[INIT] Configurando rede Wi-Fi VisionFlow AP... ");
    WiFi.softAP(WIFI_SSID, WIFI_PASS);
    
    IPAddress meuIP = WiFi.softAPIP();
    Serial.println("OK!");
    Serial.printf("[REDE] AP Ativo! SSID: %s | IP de Acesso: %s\n", WIFI_SSID, meuIP.toString().c_str());

    // 3. Define as rotas do servidor web interno
    servidorCam.on("/stream", HTTP_GET, lidarComStreamDeVideo);
    
    // Rota padrão de status da câmera
    servidorCam.on("/", HTTP_GET, []() {
        servidorCam.send(200, "text/plain", "VisionFlow ESP32-CAM Online. Acesse /stream para o video.");
    });

    servidorCam.begin();
    Serial.println("[INIT] Servidor web de vídeo iniciado na porta 80.\n");
}

// BLOCO 3: EXECUÇÃO CONTÍNUA (Loop Principal)
void loop() {
    // Processa de forma assíncrona as requisições de conexão vindas do Aplicativo mobile
    servidorCam.handleClient();
}