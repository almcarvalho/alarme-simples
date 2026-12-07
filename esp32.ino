#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Ticker.h>
#include <esp_sleep.h>

// ==========================================
// LC SISTEMAS - ALARME WIFI COM BOTÃO
// ECONOMIA DE ENTERGIA, SEM SENSOR MAGNÉTICO
// ==========================================

#define PIN_BUZZER 4
#define PIN_LED 2

#define LED_ON HIGH
#define LED_OFF LOW

const char* WEBHOOK_URL =
  "https://discord.com/your-webhook-here";

const char* NOME_WIFI = "LC-ALARME";

Ticker ticker;

// ==========================================
// CONTROLE DO LED
// ==========================================

void piscarLED() {
  digitalWrite(PIN_LED, !digitalRead(PIN_LED));
}

void ledPiscando() {
  ticker.detach();
  ticker.attach(0.3, piscarLED);
}

void ledAceso() {
  ticker.detach();
  digitalWrite(PIN_LED, LED_ON);
}

void ledApagado() {
  ticker.detach();
  digitalWrite(PIN_LED, LED_OFF);
}

// ==========================================
// BUZZER
// ==========================================

void bipar(int quantidade) {

  for (int i = 0; i < quantidade; i++) {

    tone(PIN_BUZZER, 2500);
    delay(250);

    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, LOW);

    delay(200);
  }
}

// ==========================================
// REINICIAR ESP32
// ==========================================

void reiniciar() {

  ledApagado();

  Serial.println("Reiniciando ESP32...");

  delay(3000);

  ESP.restart();
}

// ==========================================
// PORTAL WIFI MANAGER
// ==========================================

void portalAberto(WiFiManager *wm) {

  Serial.println("Portal WiFiManager aberto!");

  ledPiscando();
}

// ==========================================
// CONECTAR WIFI
// ==========================================

void conectarWiFi() {

  ledPiscando();

  WiFi.mode(WIFI_STA);

  WiFiManager wm;

  wm.setAPCallback(portalAberto);
  wm.setConnectTimeout(20);
  wm.setConfigPortalTimeout(120);

  bool conectado = false;

  Serial.println("Procurando rede WiFi...");

  if (!wm.getWiFiIsSaved()) {

    conectado = wm.autoConnect(
      NOME_WIFI,
      "12345678"
    );

  } else {

    WiFi.begin();

    unsigned long inicio = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - inicio < 20000) {

      delay(250);
    }

    conectado = WiFi.status() == WL_CONNECTED;
  }

  if (!conectado) {

    Serial.println("Falha na conexao WiFi!");

    reiniciar();
  }

  Serial.println("WiFi conectado!");
  Serial.println(WiFi.localIP());

  // Aguarda a verificacao da internet.
  ledApagado();
}

// ==========================================
// VERIFICAR INTERNET
// ==========================================

bool verificarInternet() {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  HTTPClient http;

  http.setConnectTimeout(5000);
  http.setTimeout(5000);

  if (!http.begin(
    "http://connectivitycheck.gstatic.com/generate_204"
  )) {
    return false;
  }

  int codigo = http.GET();

  http.end();

  return codigo == 204;
}

// ==========================================
// ENVIAR NOTIFICACAO
// ==========================================

bool enviarNotificacao() {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  WiFiClientSecure client;

  client.setInsecure();

  HTTPClient http;

  http.setConnectTimeout(10000);
  http.setTimeout(10000);

  if (!http.begin(client, WEBHOOK_URL)) {
    return false;
  }

  http.addHeader(
    "Content-Type",
    "application/json"
  );

  String mensagem =
    "{\"content\":\"🚨 PORTA DE VIDRO! "
    "O alarme foi acionado!\"}";

  int codigoHTTP = http.POST(mensagem);

  Serial.print("Resposta HTTP: ");
  Serial.println(codigoHTTP);

  http.end();

  return codigoHTTP >= 200 &&
         codigoHTTP < 300;
}

// ==========================================
// DEEP SLEEP
// ==========================================

void dormir() {

  Serial.println("Entrando em Deep Sleep...");

  ledApagado();

  digitalWrite(PIN_BUZZER, LOW);

  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  esp_sleep_disable_wakeup_source(
    ESP_SLEEP_WAKEUP_ALL
  );

  Serial.flush();

  esp_deep_sleep_start();
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  ledApagado();

  digitalWrite(PIN_BUZZER, LOW);

  // Um bipe ao ligar.
  bipar(1);

  conectarWiFi();

  // Verifica se existe acesso a internet.
  if (!verificarInternet()) {

    Serial.println("Sem internet!");

    reiniciar();
  }

  ledAceso();

  Serial.println("Internet conectada!");

  bool enviado = false;

  while (!enviado) {

    if (WiFi.status() != WL_CONNECTED) {
      reiniciar();
    }

    if (!verificarInternet()) {

      Serial.println("Internet indisponivel!");

      reiniciar();
    }

    ledAceso();

    Serial.println("Enviando notificacao...");

    enviado = enviarNotificacao();

    if (!enviado) {

      Serial.println("Falha no envio!");

      delay(5000);
    }
  }

  Serial.println("Notificacao enviada!");

  // Dois bipes de sucesso.
  bipar(2);

  // Desliga LED, WiFi e entra em Deep Sleep.
  dormir();
}

void loop() {
}
