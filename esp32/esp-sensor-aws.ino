#include <WiFi.h>
#include <WiFiClientSecure.h> // For secure TLS connection
#include <PubSubClient.h>      // For MQTT
#include <SPIFFS.h>            // For filesystem
#include <time.h>              // For time functions
#include <HardwareSerial.h>    // For Modbus RS485

// --- Wi-Fi Configuration ---
const char* WIFI_SSID = "your_ssid"; 
const char* WIFI_PASSWORD = "your_password"; 

// --- AWS IoT Core Configuration ---
const char* AWS_IOT_ENDPOINT = "your.aws.endpoint"; // Your AWS IoT Endpoint
const int AWS_IOT_PORT = 8883; // Standard MQTT TLS port
const char* AWS_IOT_CLIENT_ID = "esp-sensor-01"; 

// --- MQTT Topics ---
const char* AWS_INITIAL_TEST_TOPIC = "esp32/initial_test"; 
const char* MODBUS_DATA_PUBLISH_TOPIC = "esp32/modbus_sensor_data"; // Topic for Modbus data

// --- Certificate File Names in SPIFFS ---
const char* CA_CERT_PATH = "/yourcerts";
const char* DEVICE_CERT_PATH = "/yourcerts";
const char* PRIVATE_KEY_PATH = "/yourcerts";

// --- NTP Configuration ---
const char* NTP_SERVER_1 = "bg.pool.ntp.org";
const char* NTP_SERVER_2 = "europe.pool.ntp.org";
const char* NTP_SERVER_3 = "pool.ntp.org";
const long GMT_OFFSET_SECONDS = 3 * 3600; // EEST is UTC+3
const int DAYLIGHT_OFFSET_SECONDS = 0;

// --- MQTT Configuration ---
const uint16_t MQTT_KEEP_ALIVE_SECONDS = 60;

// --- Modbus RS485 Configuration ---
HardwareSerial RS485Serial(2);
const int DE_RE_PIN = 4;
uint8_t modbusQuery[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x08, 0x44, 0x0C};

// --- Global Objects ---
WiFiClientSecure netClientSecure;
PubSubClient mqttClient(netClientSecure);

// --- Global Strings for Certificates ---
String globalCaCert;
String globalDeviceCert;
String globalPrivateKey;

// --- Timers ---
unsigned long lastLoopActivityTime = 0;
unsigned long lastModbusReadTime = 0;
const unsigned long MODBUS_READ_INTERVAL_MS = 10 * 1000; // 10 sec

// Helper function to read a file from SPIFFS
String readFileFromSPIFFS(fs::FS &fs, const char * path) {
  Serial.printf("[SPIFFS] Reading file: %s ... ", path);
  File file = fs.open(path, "r");
  if (!file || file.isDirectory()) {
    Serial.printf("\n  [ERROR] Failed to open file '%s' for reading or it's a directory.\n", path);
    return String();
  }
  String fileContent = file.readString();
  file.close();
  if (fileContent.length() == 0) {
    Serial.printf("\n  [WARNING] File '%s' is empty.\n", path);
  } else {
    Serial.printf("OK (Length: %d bytes)\n", fileContent.length());
  }
  return fileContent;
}

void connectToWiFi() {
  Serial.print("\n[WiFi] Attempting to connect to SSID: ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 30) {
    delay(500);
    Serial.print(".");
    retries++;
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("[WiFi] [SUCCESS] Connected!");
    Serial.print("[WiFi] IP Address: "); Serial.println(WiFi.localIP());
  } else {
    Serial.print("[WiFi] [FAILURE] Connection Failed. Status: "); Serial.println(WiFi.status());
  }
}

void syncNTPTime() {
  Serial.println("\n[NTP] Configuring time...");
  configTime(GMT_OFFSET_SECONDS, DAYLIGHT_OFFSET_SECONDS, NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3);
  struct tm timeinfo;
  timeinfo.tm_year = 0;
  Serial.print("[NTP] Waiting for synchronization (up to 90s)...");
  int ntp_retries = 0;
  const int max_ntp_retries = 90;
  while (timeinfo.tm_year < (2023 - 1900) && ntp_retries < max_ntp_retries) {
    if (getLocalTime(&timeinfo, 1000)) {
      if (timeinfo.tm_year > (2023 - 1900)) {
        Serial.println("\n[NTP] [SUCCESS] Time appears to be synchronized!");
        break;
      }
    }
    Serial.print(".");
    delay(1000);
    ntp_retries++;
  }
  Serial.println();
  if (timeinfo.tm_year > (2023 - 1900)) {
    char timeString[80];
    strftime(timeString, sizeof(timeString), "%A, %B %d %Y %H:%M:%S %Z", &timeinfo);
    Serial.print("[NTP] Current synchronized local time: "); Serial.println(timeString);
  } else {
    Serial.println("[NTP] [FAILURE] Time Synchronization Failed.");
    Serial.print("[NTP]   Last attempted year: "); Serial.println(timeinfo.tm_year + 1900);
  }
}

bool configureSecureClientFromGlobalCerts() {
    Serial.println("[TLSCONFIG-Helper] Configuring secure client with globally loaded certificates...");
    if (globalCaCert.length() == 0 || globalDeviceCert.length() == 0 || globalPrivateKey.length() == 0) {
        Serial.println("[TLSCONFIG-Helper] [ERROR] One or more global certificate strings are empty. Load them in setup() first.");
        return false;
    }
    netClientSecure.setCACert(globalCaCert.c_str());
    netClientSecure.setCertificate(globalDeviceCert.c_str());
    netClientSecure.setPrivateKey(globalPrivateKey.c_str());
    Serial.println("[TLSCONFIG-Helper] Network client configured with global certificates.");
    return true;
}

String readModbusHexData() {
  Serial.println("\n[MODBUS_READ] Entering readModbusHexData function...");
  digitalWrite(DE_RE_PIN, HIGH);
  delayMicroseconds(500); 
  RS485Serial.write(modbusQuery, sizeof(modbusQuery));
  RS485Serial.flush();    
  delayMicroseconds(500); 
  digitalWrite(DE_RE_PIN, LOW);

  String hexStr = "";
  uint8_t responseBuffer[64]; 
  int bytesRead = 0;
  unsigned long functionStartTime = millis();
  const unsigned long totalTimeoutMs = 1000; 

  Serial.print("[MODBUS_READ] Waiting for response (total timeout: ");
  Serial.print(totalTimeoutMs);
  Serial.println("ms)...");
  
  unsigned long firstByteTimeoutStart = millis();
  while (!RS485Serial.available() && (millis() - firstByteTimeoutStart < 300)) { 
    if (millis() - functionStartTime > totalTimeoutMs) { 
        Serial.println("\n[MODBUS_READ] ERROR: Total transaction timeout exceeded while waiting for first byte.");
        return ""; 
    }
    delay(1); 
  }

  if (RS485Serial.available()) {
    Serial.println("\n[MODBUS_READ] Response started. Reading subsequent bytes...");
    unsigned long lastByteTime = millis();
    while ((millis() - lastByteTime < 50) && bytesRead < sizeof(responseBuffer)) { 
      if (millis() - functionStartTime > totalTimeoutMs) { 
          Serial.println("\n[MODBUS_READ] ERROR: Total transaction timeout exceeded while reading subsequent bytes.");
          break; 
      }
      if (RS485Serial.available()) {
        responseBuffer[bytesRead++] = RS485Serial.read();
        lastByteTime = millis(); 
      }
    }
    Serial.printf("[MODBUS_READ] Received %d bytes.\n", bytesRead);
    
    for (int i = 0; i < bytesRead; i++) {
      char tempHex[4]; 
      sprintf(tempHex, "%02X", responseBuffer[i]);
      hexStr += tempHex;
      if (i < bytesRead - 1) {
        hexStr += " "; 
      }
    }
    hexStr.toUpperCase(); 
    Serial.print("[MODBUS_READ] Raw Hex Response: "); Serial.println(hexStr);
  } else {
    Serial.println("\n[MODBUS_READ] ERROR: No response received (first byte timeout or total timeout).");
  }
  Serial.println("[MODBUS_READ] Exiting readModbusHexData function.");
  return hexStr;
}

String getISO8601Timestamp() {
  struct tm timeinfo;
  configTime(0, 0, NTP_SERVER_1); 
  if (!getLocalTime(&timeinfo, 5000)) { 
    Serial.println("[TIME] ERROR: Failed to obtain UTC time for timestamp.");
    configTime(GMT_OFFSET_SECONDS, DAYLIGHT_OFFSET_SECONDS, NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3);
    return "TIMESTAMP_ERROR";
  }
  char time_buffer[30]; 
  strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  configTime(GMT_OFFSET_SECONDS, DAYLIGHT_OFFSET_SECONDS, NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3);
  getLocalTime(&timeinfo); 
  return String(time_buffer);
}


void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }
  delay(1000);
  Serial.println("\n--- ESP32: Send Modbus Data to AWS IoT (Manual JSON) ---");
  Serial.print("Using Client ID: "); Serial.println(AWS_IOT_CLIENT_ID); 

  pinMode(DE_RE_PIN, OUTPUT);
  digitalWrite(DE_RE_PIN, LOW);
  RS485Serial.begin(9600, SERIAL_8N1, 16, 17);
  Serial.println("[MODBUS] RS485 Serial Initialized.");

  connectToWiFi();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[FATAL] Wi-Fi not connected. Halting.");
    while (1) delay(100);
  }

  if (!SPIFFS.begin(true)) {
    Serial.println("[SPIFFS] [FATAL ERROR] Mount Failed! Halting.");
    while (1) delay(100);
  }
  Serial.println("[SPIFFS] [SUCCESS] Mounted.");

  Serial.println("\n[CERTLOAD-Global] Loading certificates into global strings...");
  globalCaCert = readFileFromSPIFFS(SPIFFS, CA_CERT_PATH);
  globalDeviceCert = readFileFromSPIFFS(SPIFFS, DEVICE_CERT_PATH);
  globalPrivateKey = readFileFromSPIFFS(SPIFFS, PRIVATE_KEY_PATH);

  if (globalCaCert.length() == 0 || globalDeviceCert.length() == 0 || globalPrivateKey.length() == 0) {
      Serial.println("[CERTLOAD-Global] [FATAL ERROR] Failed to load one or more certificates into global strings. Halting.");
      while(1) delay(100);
  }
  Serial.println("[CERTLOAD-Global] [SUCCESS] Certificates loaded into global strings.");

  syncNTPTime();
  struct tm timeinfo;
  getLocalTime(&timeinfo);
  if (timeinfo.tm_year < (2023 - 1900)) {
      Serial.println("[FATAL] Time is not accurately synchronized. Halting.");
      while(1) delay(100);
  }

  if (!configureSecureClientFromGlobalCerts()) {
      Serial.println("[FATAL] Initial certificate configuration failed. Halting.");
      while(1) delay(100);
  }
  
  mqttClient.setServer(AWS_IOT_ENDPOINT, AWS_IOT_PORT);
  mqttClient.setKeepAlive(MQTT_KEEP_ALIVE_SECONDS);
  Serial.print("[MQTT] Keep-alive interval set to: "); Serial.print(MQTT_KEEP_ALIVE_SECONDS); Serial.println(" seconds.");
  Serial.print("[MQTT] Modbus data will be published to: "); Serial.println(MODBUS_DATA_PUBLISH_TOPIC);

  Serial.println("\n[AWSCONNECT-Setup] Attempting to connect to AWS IoT Core...");
  int retries = 0;
  while (!mqttClient.connected() && retries < 3) {
    retries++;
    Serial.print("[AWSCONNECT-Setup]   Connection attempt #"); Serial.println(retries);
    if (mqttClient.connect(AWS_IOT_CLIENT_ID)) { 
      Serial.println("[AWSCONNECT-Setup] [SUCCESS] Successfully connected to AWS IoT Core!");
      String initialPayload = "ESP32 Modbus Gateway Online @ " + String(millis());
      if (mqttClient.publish(AWS_INITIAL_TEST_TOPIC, initialPayload.c_str())) {
         Serial.print("[AWSCONNECT-Setup]   Initial test message published successfully to: ");
         Serial.println(AWS_INITIAL_TEST_TOPIC);
      } else {
         Serial.println("[AWSCONNECT-Setup]   [FAILURE] Initial test message publish failed.");
      }
    } else {
      Serial.print("[AWSCONNECT-Setup] [FAILURE] Connection failed, rc = "); Serial.println(mqttClient.state());
      delay(3000); 
    }
  }

  if (!mqttClient.connected()) {
    Serial.println("[AWSCONNECT-Setup] [FAILURE] Could not connect to AWS IoT Core in setup.");
  }

  Serial.println("\n--- Setup End ---");
  lastLoopActivityTime = millis();
  lastModbusReadTime = millis() - MODBUS_READ_INTERVAL_MS + 10000; // Schedule first Modbus read in ~10s
}

void loop() {
  unsigned long currentTime = millis();

  if (WiFi.status() != WL_CONNECTED) {
    if (currentTime - lastLoopActivityTime > 5000) {
        Serial.println("[LOOP] WiFi is DISCONNECTED. Attempting to reconnect WiFi...");
        connectToWiFi(); 
        lastLoopActivityTime = currentTime;
    }
    delay(1000);
    return; 
  }

  if (!mqttClient.connected()) {
    if (currentTime - lastLoopActivityTime > 5000) { 
        Serial.println("[LOOP] MQTT client is DISCONNECTED. Attempting robust reconnection...");
        struct tm timeinfo; getLocalTime(&timeinfo);
        if (timeinfo.tm_year < (2023 - 1900)) {
            Serial.println("[LOOP]   Time out of sync. Re-syncing NTP..."); syncNTPTime();
            getLocalTime(&timeinfo); 
            if (timeinfo.tm_year < (2023 - 1900)) {
                Serial.println("[LOOP]   NTP re-sync failed. Delaying AWS reconnect.");
                lastLoopActivityTime = currentTime; delay(10000); return;
            }
        }
        Serial.println("[LOOP]   Stopping existing netClientSecure session (if any)...");
        netClientSecure.stop(); 
        delay(250); 

        Serial.println("[LOOP]   Re-configuring secure client with GLOBAL certificates for reconnection...");
        if (!configureSecureClientFromGlobalCerts()) { 
            Serial.println("[LOOP]   [ERROR] Failed to re-configure secure client using global certs. Skipping connect attempt.");
            lastLoopActivityTime = currentTime; delay(10000); 
            return;
        }
        
        Serial.println("[LOOP]   Re-initializing MQTT client with (potentially) refreshed netClientSecure...");
        mqttClient.setClient(netClientSecure); 
        mqttClient.setServer(AWS_IOT_ENDPOINT, AWS_IOT_PORT);
        mqttClient.setKeepAlive(MQTT_KEEP_ALIVE_SECONDS);

        Serial.print("[LOOP]   Attempting MQTT connect. Client ID: "); Serial.println(AWS_IOT_CLIENT_ID);
        if (mqttClient.connect(AWS_IOT_CLIENT_ID)) { 
            Serial.println("[LOOP]   [SUCCESS] Reconnected to AWS IoT Core!");
        } else {
            Serial.print("[LOOP]   [FAILURE] AWS Reconnection failed, rc = "); Serial.println(mqttClient.state());
            Serial.println("[LOOP]     Ensure Core Debug Level is 'Verbose' for detailed TLS errors.");
        }
        lastLoopActivityTime = currentTime;
    }
    delay(1000); 
    return;
  }

  if (!mqttClient.loop()) { 
    Serial.println("[LOOP] [CRITICAL] mqttClient.loop() returned false. MQTT State: " + String(mqttClient.state()));
    if (!mqttClient.connected()) { 
        Serial.println("[LOOP]   MQTT client now DISCONNECTED after loop() issue.");
    }
    if (netClientSecure.connected()) { 
        Serial.println("[LOOP]   mqttClient.loop() failed, explicitly stopping netClientSecure to force clean reconnect.");
        netClientSecure.stop();
    }
  } else {
    // Read and Publish Modbus Data
    if (currentTime - lastModbusReadTime >= MODBUS_READ_INTERVAL_MS) {
        lastModbusReadTime = currentTime;
        
        Serial.println("\n[MODBUS_CYCLE] --- Attempting Modbus Read and Publish ---");
        String modbusHexData = readModbusHexData(); 
        Serial.print("[MODBUS_CYCLE] readModbusHexData returned. Length: "); Serial.println(modbusHexData.length());

        if (modbusHexData.length() > 0) { 
            Serial.println("[MODBUS_CYCLE] Valid Modbus data received. Preparing MANUAL JSON...");
            
            // Manually construct the JSON payload
            String payload = "{";
            payload += "\"device_id\":\"" + String(AWS_IOT_CLIENT_ID) + "\",";
            payload += "\"timestamp\":\"" + getISO8601Timestamp() + "\",";
            payload += "\"raw_modbus_response\":\"" + modbusHexData + "\"";
            payload += "}";
            
            Serial.println("[MODBUS_CYCLE] Adding 500ms delay BEFORE MANUAL JSON publish...");
            delay(50); 

            Serial.print("[MODBUS_PUB] Publishing MANUAL JSON to: "); Serial.println(MODBUS_DATA_PUBLISH_TOPIC);
            Serial.println(payload); // Log the manually constructed payload

            if (mqttClient.publish(MODBUS_DATA_PUBLISH_TOPIC, payload.c_str())) {
                Serial.println("[MODBUS_PUB] MANUAL JSON data published successfully.");
            } else {
                Serial.println("[MODBUS_PUB] [FAILURE] MANUAL JSON data publish failed. MQTT State: " + String(mqttClient.state()));
            }
            
            Serial.println("[MODBUS_PUB] Longer delay (3000ms) immediately AFTER MANUAL JSON publish call.");
            delay(3000); 
            
        } else {
            Serial.println("[MODBUS_CYCLE] No valid Modbus data read, or read failed. Skipping publish.");
        }
        Serial.println("[MODBUS_CYCLE] --- Modbus Read and Publish Cycle End ---");
    }
  }
  delay(100); 
}
