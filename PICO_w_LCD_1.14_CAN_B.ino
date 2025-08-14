#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include <mcp_can.h>
#include <WiFi.h>
#include <WiFiUDP.h>

// Wi-Fi設定
const char* ssid = "Buffalo-G-A620";
const char* password = "fskidha466f84"; // 実際のパスワードに置き換えてください

// UDP設定
WiFiUDP udp;
const unsigned int localUdpPort = 1000;
char incomingPacket[255];  // 受信バッファ

// SPI1を使用 (GP10=SCK, GP11=MOSI)
#define TFT_CS     9
#define TFT_RST    12
#define TFT_DC     8
#define TFT_BL     13    // バックライト制御ピン

// Adafruit_ST7789オブジェクト作成（CS, DC, RST）
Adafruit_ST7789 tft = Adafruit_ST7789(&SPI1, TFT_CS, TFT_DC, TFT_RST);

// Pico-CAN-B の設定
const int SPI_CS_PIN = 17;  // Pico-CAN-B の CS ピン
MCP_CAN CAN(SPI_CS_PIN);    // MCP_CANインスタンス

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Wi-Fi接続
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);

int retry = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
    retry++;
    if (retry > 15) {
      Serial.println("\nFailed to connect to WiFi");
      while (true); // 無限ループ
    }
  }

  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // UDPポートの開始
  udp.begin(localUdpPort);
  Serial.print("Listening on UDP port ");
  Serial.println(localUdpPort);

  // バックライト制御ピンを出力に設定し、ONにする
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);  // HIGHで点灯、LOWで消灯（逆のモジュールもあり）

  // SPI1ピンに切り替え
  SPI1.setTX(11);  // MOSI
  SPI1.setSCK(10); // SCK
  tft.setSPISpeed(1000000); // SPIスピード調整
  tft.init(135, 240, SPI_MODE3); // ST7789: 幅135 x 高さ240

  tft.setRotation(3); // 回転（0〜3で調整）
  tft.fillScreen(ST77XX_BLACK);
  // tft.setTextColor(ST77XX_WHITE);
  // tft.setTextSize(2);
  // tft.setCursor(10, 10);
  // tft.println("Hello Pico LCD!");

  // SPI0のピン割り当てを手動で指定（安全）
  SPI.setSCK(6);
  SPI.setTX(7);
  SPI.setRX(4);
  SPI.begin();  // SPI0 開始

  // MCP2515初期化
  while (CAN_OK != CAN.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ)) {
    Serial.println("CAN初期化失敗");
    delay(1000);
  }
  Serial.println("CAN初期化成功");
}

int counter = 0;
void loop() {
  tft.fillScreen(ST77XX_BLACK); // 毎回背景を消す
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(0, 0);
  tft.print(WiFi.localIP());
  tft.setCursor(70,0);
  tft.print(":");
  tft.setCursor(75, 0);
  tft.print(localUdpPort);
  // counter++;                    // カウントアップ
  tft.setCursor(0,10);
  tft.print("Message: ");
  tft.setCursor(50,10);
  tft.print(incomingPacket);

  byte data[] = {0x02, 0x01, 0x0C, 0,0,0,0,0};
  if (CAN.sendMsgBuf(0x7DF, 0, 8, data) == CAN_OK)
    Serial.println("PID 0x0C req sent");

  if (CAN.checkReceive() == CAN_MSGAVAIL) {
    byte len, buf[8];
    unsigned long id = CAN.getCanId();
    CAN.readMsgBuf(&len, buf);
    Serial.print("ID=0x"); Serial.print(id, HEX);
    Serial.print(" data:");
    for (int i=0;i<len;i++){ Serial.printf(" %02X", buf[i]); }
    Serial.println();
  }

  delay(1000);                  // 1秒待つ

  int packetSize = udp.parsePacket();
  if (packetSize) {
    // 受信データを読み込む
    int len = udp.read(incomingPacket, 255);
    if (len > 0) {
      incomingPacket[len] = 0;  // null-terminate
    }

    Serial.print("Received packet from ");
    Serial.print(udp.remoteIP());
    Serial.print(":");
    Serial.println(udp.remotePort());
    Serial.print("Message: ");
    Serial.println(incomingPacket);

    // "hello" を返信
    udp.beginPacket(udp.remoteIP(), udp.remotePort());
    udp.write("hello");
    udp.endPacket();
  }

  delay(10); // 軽く休憩
}

