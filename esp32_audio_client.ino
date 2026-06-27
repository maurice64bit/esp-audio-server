#include <WiFi.h>
#include <ArduinoWebsockets.h>
#include <driver/i2s.h>

const char* ssid = "Maurice64bit";
const char* password = "pineapple";

const char* websockets_server_url = "wss://esp-audio-receiver.onrender.com/stream";

#define I2S_WS 25
#define I2S_SD 33
#define I2S_SCK 32
#define I2S_PORT I2S_NUM_0

using namespace websockets;
WebsocketsClient client;

const int BLOCK_SIZE = 512;
int16_t audioBuffer[BLOCK_SIZE];

void setupI2S() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK,
    .ws_io_num = I2S_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_SD
  };

  i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_PORT, &pin_config);
}

bool connectToServer() {
  client.setInsecure();
  client.addHeader("User-Agent", "ESP32-AudioBug");

  Serial.println("Connecting to Render server...");
  bool connected = client.connect(websockets_server_url);

  if (connected) {
    Serial.println("[WS] Connected to Render successfully!");
  } else {
    Serial.println("[WS] Connection to Render failed!");
  }

  return connected;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.print("Connecting to Wi-Fi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected!");

  setupI2S();
  connectToServer();
}

void loop() {
  if (!client.available()) {
    Serial.println("Connection lost. Reconnecting...");
    connectToServer();
    delay(5000);
    return;
  }

  client.poll();

  size_t bytesRead = 0;
  i2s_read(I2S_PORT, audioBuffer, sizeof(audioBuffer), &bytesRead, portMAX_DELAY);

  if (bytesRead > 0) {
    client.sendBinary(reinterpret_cast<char*>(audioBuffer), bytesRead);
  }
}
