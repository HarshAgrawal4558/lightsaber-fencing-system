/*
  ============================================================
  esp32c6_hotspot.ino  --  Seeed XIAO ESP32-C6
  Fencing Data Bridge

  Stripped down to essentials -- no HTML, no game logic,
  no NVS. Just reads UART from TM4C and serves raw data.
  All game logic lives in the local website (index.html).

  Wiring:
    GPIO17 (RX) <- TM4C PE5 (TX)   sensor data in
    GPIO16 (TX) -> TM4C PE4 (RX)   start/end signals out
    GND         -- TM4C GND

  Packet format from TM4C:
    "LREF=<v>,RREF=<v>,LSIG=<v>,RSIG=<v>,LHIT=<v>,RHIT=<v>\n"

  Endpoints:
    GET  /data   -> JSON sensor snapshot
    POST /cmd    -> send 'S' (start) or 'E' (end) to TM4C
  ============================================================
*/

#include <WiFi.h>
#include <WebServer.h>

// ---- Credentials ------------------------------------------
const char* WIFI_SSID = "HarshPC";
const char* WIFI_PASS = "455812345";

// ---- Pins -------------------------------------------------
#define RX_PIN    17
#define TX_PIN    16
#define BAUD_RATE 115200

// ---- Hardware ---------------------------------------------
HardwareSerial myUART(1);
WebServer      server(80);
String         espIP = "";

// ---- Latest sensor values (updated on each UART packet) ---
int lref = 0, rref = 0;
int lsig = 0, rsig = 0;
int lhit = 0, rhit = 0;
int packetCount = 0;

// ---- UART receive buffer ----------------------------------
static char    s_buf[256];
static uint8_t s_idx = 0;

// ==========================================================
//  UART parsing
// ==========================================================

int parseField(String packet, String key) {
    int idx = packet.indexOf(key + "=");
    if (idx < 0) return 0;
    idx += key.length() + 1;
    int end = packet.indexOf(',', idx);
    if (end < 0) end = packet.length();
    return packet.substring(idx, end).toInt();
}

void parseLine(String line) {
    line.trim();
    if (line.length() == 0) return;
    lref = parseField(line, "LREF");
    rref = parseField(line, "RREF");
    lsig = parseField(line, "LSIG");
    rsig = parseField(line, "RSIG");
    lhit = parseField(line, "LHIT");
    rhit = parseField(line, "RHIT");
    packetCount++;
}

// ==========================================================
//  CORS helper -- required so local index.html can fetch
// ==========================================================

void addCORS() {
    server.sendHeader("Access-Control-Allow-Origin",  "*");
    server.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

// ==========================================================
//  API endpoints
// ==========================================================

// GET /data -- returns latest sensor values as JSON
void handleData() {
    int ldelta = abs(lsig - lref);
    int rdelta = abs(rsig - rref);

    unsigned long secs = millis() / 1000;
    unsigned long mins = secs / 60;
    secs = secs % 60;
    char uptime[16];
    sprintf(uptime, "%02lu:%02lu", mins, secs);

    String json = "{";
    json += "\"lref\":"    + String(lref)    + ",";
    json += "\"rref\":"    + String(rref)    + ",";
    json += "\"lsig\":"    + String(lsig)    + ",";
    json += "\"rsig\":"    + String(rsig)    + ",";
    json += "\"lhit\":"    + String(lhit)    + ",";
    json += "\"rhit\":"    + String(rhit)    + ",";
    json += "\"ldelta\":"  + String(ldelta)  + ",";
    json += "\"rdelta\":"  + String(rdelta)  + ",";
    json += "\"pkts\":"    + String(packetCount) + ",";
    json += "\"uptime\":\"" + String(uptime) + "\"";
    json += "}";

    addCORS();
    server.send(200, "application/json", json);
}

// POST /cmd -- send control signal to TM4C
// Body: "cmd=S"  to start a round
//       "cmd=E"  to end the round/match
void handleCmd() {
    addCORS();

    // Handle preflight OPTIONS request from browser
    if (server.method() == HTTP_OPTIONS) {
        server.send(204);
        return;
    }

    String body = server.arg("plain");
    int ci = body.indexOf("cmd=");
    if (ci >= 0 && ci + 4 < (int)body.length()) {
        char cmd = body[ci + 4];
        if (cmd == 'S' || cmd == 'E') {
            myUART.write(cmd);
            Serial.printf("[CMD] Sent '%c' to TM4C\n", cmd);
            server.send(200, "text/plain", "OK");
            return;
        }
    }
    server.send(400, "text/plain", "Bad request");
}

// OPTIONS preflight for /data (some browsers send this first)
void handleOptions() {
    addCORS();
    server.send(204);
}

// ==========================================================
//  Wi-Fi
// ==========================================================

void connectWiFi() {
    Serial.printf("\nConnecting to '%s'", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    if (WiFi.status() == WL_CONNECTED) {
        espIP = WiFi.localIP().toString();
        Serial.println(" Connected!");
        Serial.println("============================================");
        Serial.printf("  ESP32 IP: http://%s\n", espIP.c_str());
        Serial.println("  Enter this IP in the website settings.");
        Serial.println("============================================\n");
    } else {
        Serial.println("\n[ERROR] Wi-Fi failed. Check hotspot is ON.");
        delay(5000);
        ESP.restart();
    }
}

// ==========================================================
//  Setup
// ==========================================================

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== XIAO ESP32-C6 | Fencing Data Bridge ===");

    connectWiFi();

    myUART.begin(BAUD_RATE, SERIAL_8N1, RX_PIN, TX_PIN);
    Serial.printf("UART: RX=GPIO%d TX=GPIO%d @ %d baud\n", RX_PIN, TX_PIN, BAUD_RATE);

    server.on("/data",    HTTP_GET,     handleData);
    server.on("/cmd",     HTTP_POST,    handleCmd);
    server.on("/data",    HTTP_OPTIONS, handleOptions);
    server.on("/cmd",     HTTP_OPTIONS, handleOptions);
    server.begin();

    Serial.println("Ready. Open website and enter ESP32 IP.\n");
}

// ==========================================================
//  Loop
// ==========================================================

void loop() {
    server.handleClient();

    // Read UART from TM4C -- max 64 bytes per loop to keep server responsive
    uint8_t bytesRead = 0;
    while (myUART.available() && bytesRead < 64) {
        char c = myUART.read();
        bytesRead++;
        if (c == '\n') {
            s_buf[s_idx] = '\0';
            if (s_idx > 0 && s_buf[s_idx - 1] == '\r') s_buf[s_idx - 1] = '\0';
            String line = String(s_buf);
            line.trim();
            if (line.length() > 0) parseLine(line);
            s_idx = 0;
        } else {
            if (s_idx < 255) s_buf[s_idx++] = c;
            else             s_idx = 0;
        }
    }
}