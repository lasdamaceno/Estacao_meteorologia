#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// --- CONFIGURAÇÕES DE WI-FI ---
const char* ssid = "NOME_DA_REDE_WIFI";
const char* password = "SENHA";

// --- CONFIGURAÇÕES DO DISPLAY OLED ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- CONFIGURAÇÕES DO DHT11 ---
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Servidor Web na porta 80
WebServer server(80);

// Variáveis globais para armazenar as leituras
float temperatura = 0.0;
float umidade = 0.0;
float sensacao = 0.0;
unsigned long ultimaLeitura = 0;

// --- PÁGINA HTML ---
String gerarHTML() {
  String html = "<!DOCTYPE html><html lang='pt-BR'><head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<meta http-equiv='refresh' content='5'>"; 
  html += "<title>Estação Meteorológica ESP32</title>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; background-color: #121212; color: #ffffff; text-align: center; margin: 0; padding: 20px; }";
  html += "h1 { color: #00e5ff; font-size: 24px; }";
  html += ".container { display: flex; flex-direction: column; align-items: center; gap: 15px; max-width: 350px; margin: auto; }";
  html += ".card { background-color: #1e1e1e; border-radius: 12px; padding: 20px; width: 100%; box-shadow: 0 4px 8px rgba(0,0,0,0.4); border-left: 5px solid #00e5ff; }";
  html += ".label { font-size: 14px; color: #aaaaaa; text-transform: uppercase; }";
  html += ".valor { font-size: 36px; font-weight: bold; margin-top: 5px; }";
  html += ".temp { border-left-color: #ff5252; } .umid { border-left-color: #448aff; } .sens { border-left-color: #ffab40; }";
  html += "</style></head><body>";
  
  html += "<h1>Estação Meteorológica</h1>";
  html += "<div class='container'>";
  
  html += "<div class='card temp'><div class='label'>Temperatura</div><div class='valor'>" + String(temperatura, 1) + " &deg;C</div></div>";
  html += "<div class='card umid'><div class='label'>Umidade</div><div class='valor'>" + String(umidade, 1) + " %</div></div>";
  html += "<div class='card sens'><div class='label'>Sensação Térmica</div><div class='valor'>" + String(sensacao, 1) + " &deg;C</div></div>";
  
  html += "</div><p style='color:#666; font-size:12px; margin-top:20px;'>Atualiza automaticamente a cada 5s</p>";
  html += "</body></html>";
  return html;
}

// Função chamada quando alguém acessa o IP do ESP32
void handleRoot() {
  server.send(200, "text/html", gerarHTML());
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  // Inicializa Display
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("Falha no OLED"));
    while (true);
  }
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 10);
  display.println("Conectando Wi-Fi...");
  display.display();

  // Inicializa DHT11
  dht.begin();

  // Conecta ao Wi-Fi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWi-Fi Conectado!");
  Serial.print("Acesse no navegador: http://");
  Serial.println(WiFi.localIP());

  // Inicia o Servidor Web
  server.on("/", handleRoot);
  server.begin();
}

void loop() {
  server.handleClient();

  // Lê o sensor a cada 2,5 segundos 
  if (millis() - ultimaLeitura >= 2500) {
    ultimaLeitura = millis();

    float u = dht.readHumidity();
    float t = dht.readTemperature();

    if (!isnan(u) && !isnan(t)) {
      umidade = u;
      temperatura = t;
      sensacao = dht.computeHeatIndex(temperatura, umidade, false);
    }

    // Atualiza Display OLED 
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print("IP: ");
    display.println(WiFi.localIP());
    display.drawLine(0, 10, 128, 10, WHITE);

    display.setCursor(0, 18);
    display.print("Temp: "); display.print(temperatura, 1); display.println(" C");

    display.setCursor(0, 34);
    display.print("Umid: "); display.print(umidade, 1); display.println(" %");

    display.setCursor(0, 50);
    display.print("Sens: "); display.print(sensacao, 1); display.println(" C");

    display.display();
  }
}