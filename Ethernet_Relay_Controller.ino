#include <SPI.h>
#include <WiFi.h>
#include <Arduino.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <EthernetENC.h> // For ENC28J60 module
#include <ESPmDNS.h>

// --- USER CONFIGURATION START ---

// 1. MAC Address (Placeholder: Use a unique MAC if using a static address)
// The code primarily uses the device's soft AP MAC (mak) via esp_read_mac(), 
// but this placeholder is kept for completeness.
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED }; 

// 2. Remote Server Settings (Change these to your actual server IP/domain)
char server[] = "192.168.1.100";  // DEMO IP: Remote server IP or domain for logging
String host = "192.168.1.100";    // DEMO HOST: Must match the server IP/domain
String phpLocation = "/device_log.php"; // Path to your logging script

// 3. Static IP Address (Change this to an unused IP on your local network)
// This is used if DHCP fails. Using a typical C-class network demo.
IPAddress ip(192, 168, 1, 115); 

// 4. Security Credentials (Change these for your security)
const char* ota_id = "your_ota_user";       // DEMO: OTA Username (currently commented out)
const char* ota_password = "your_ota_pass"; // DEMO: OTA Password (currently commented out)
String apiKeyValue = "YOUR_API_KEY_HERE";   // DEMO: API Key for server authentication

// 5. Hardware Configuration
// GPIO 32 and 33 are used for the Relays. 
// Ethernet.init(5) is for the ENC28J60 Chip Select (CS) pin on GPIO 5.

// --- USER CONFIGURATION END ---


// Network Objects
EthernetServer server1(80);
EthernetClient client;

// Global Variables
unsigned long startTime, lockOnTime, ethernetConTime;
bool cardHit = false, relayState, orderProcess = false, ethernetConfigured;
String readString; // Stores incoming HTTP request
uint8_t mak[6];    // Holds the actual MAC address read from the ESP32 chip

#if defined(ESP8266)
String Chipid;
#elif defined(ESP32)
uint32_t Chipid = 0; // Stores the unique ID of the ESP32
#endif

// --- Helper Functions ---

// Function to generate a unique Chip ID for ESP32/ESP8266
void chip_id() {
#if defined(ESP32)
  // ESP32 uses the lower 48 bits of the eFuse MAC
  for (int i = 0; i < 17; i = i + 8) {
    Chipid |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i;
  }
#elif defined(ESP8266)
  Chipid = String(ESP.getChipId(), DEC);
#endif
}

// Function to handle incoming web server requests (Local Control)
void webInt() {
  client = server1.available();
  if (client) {
    readString = ""; // Clear string for new request
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        // Read char by char HTTP request header
        if (readString.length() < 100) {
          readString += c;
        }
        
        // If HTTP request header has ended (end of line)
        if (c == '\n') {
          Serial.println(readString); // Print request for debugging
          
          // --- Send HTTP Response Header ---
          client.println("HTTP/1.1 200 OK");
          client.println("Content-Type: text/html");
          client.println();
          
          // --- Send HTML Body for Web Interface ---
          client.println("<HTML>");
          client.println("<HEAD>");
          // Uses an external stylesheet URL for simple formatting
          client.println("<link rel='stylesheet' type='text/css' href='https://randomnerdtutorials.com/ethernetcss.css' />");
          client.println("<TITLE>ESP32 Ethernet Relay Control</TITLE>");
          client.println("</HEAD>");
          client.println("<BODY>");
          client.println("<H1>ESP32 Ethernet Relay Controller</H1>");
          client.println("<hr />");
          client.println("<H2>Current IP: " + Ethernet.localIP().toString() + "</H2>");
          client.println("<br />");
          
          // Relay 1 Control Links
          client.println("<a href=\"/?button1on\"\">Turn On Relay 1</a>");
          client.println("<a href=\"/?button1off\"\">Turn Off Relay 1</a><br />");
          client.println("<br />");
          client.println("<a href=\"/?button1restart\"\">Relay 1 Restart (10s)</a>");
          client.println("<p>Relay 1 Status: " + (digitalRead(32) == HIGH ? String("OFF") : String("ON")) + "</p>");
          
          client.println("<br />");
          client.println("<hr />");
          client.println("<br />");
          
          // Relay 2 Control Links
          client.println("<a href=\"/?button2on\"\">Turn On Relay 2</a>");
          client.println("<a href=\"/?button2off\"\">Turn Off Relay 2</a><br />");
          client.println("<br />");
          client.println("<a href=\"/?button2restart\"\">Relay 2 Restart (10s)</a>");
          client.println("<p>Relay 2 Status: " + (digitalRead(33) == HIGH ? String("OFF") : String("ON")) + "</p>");
          
          client.println("<br />");
          client.println("</BODY>");
          client.println("</HTML>");
          
          delay(1);
          client.stop(); // Disconnect from the client
          
          // --- Process Relay Commands ---
          // NOTE: Relays are typically Active-LOW, so HIGH = OFF, LOW = ON.
          if (readString.indexOf("?button1on") > 0) {
            digitalWrite(32, LOW);  // Active-LOW: Turn Relay 1 ON
          }
          if (readString.indexOf("?button1off") > 0) {
            digitalWrite(32, HIGH); // Active-LOW: Turn Relay 1 OFF
          }
          if (readString.indexOf("?button1restart") > 0) {
            digitalWrite(32, LOW);  // ON
            delay(10000);
            digitalWrite(32, HIGH); // OFF
          }
          if (readString.indexOf("?button2on") > 0) {
            digitalWrite(33, LOW);  // Active-LOW: Turn Relay 2 ON
          }
          if (readString.indexOf("?button2off") > 0) {
            digitalWrite(33, HIGH); // Active-LOW: Turn Relay 2 OFF
          }
          if (readString.indexOf("?button2restart") > 0) {
            digitalWrite(33, LOW);  // ON
            delay(10000);
            digitalWrite(33, HIGH); // OFF
          }
          
          readString = ""; // Reset string for next request
          break; // Exit the while(client.connected()) loop
        }
      }
    }
  }
}

// Function to send device data to the remote PHP server (Client Function)
void sendData() {
  Ethernet.maintain(); // DHCP lease renewal

  Serial.println(F("Connecting to network..."));
  if (client.connect(server, 80)) {
    Serial.println(F("Making HTTP POST request to remote server"));
    
    // Construct the POST data string
    String data1 = "api_key=" + apiKeyValue + 
                   "&device_id=" + Chipid + 
                   "&router_ssid=na" + 
                   "&router_password=na" + 
                   "&device_ip=" + Ethernet.localIP().toString() + 
                   "&ota_id=na" + 
                   "&ota_password=na";
                   
    // Send HTTP Headers
    client.println("POST " + phpLocation + " HTTP/1.1");
    client.println("HOST: " + host);
    client.println("User-Agent: Arduino/1.8.19");
    client.println("Connection: close");
    client.println("Content-Type: application/x-www-form-urlencoded;");
    client.print("Content-Length: ");
    client.println(data1.length());
    client.println();
    
    // Send POST Data
    client.println(data1);
    client.println();

    // Read response from the server
    while (client.connected()) {
      if (client.available()) {
        String payload = client.readStringUntil('\n'); // Read header lines
        if (payload == "\r") {
          break; // End of HTTP headers
        }
      }
    }
    
    // Read and print the actual payload (response body) from the PHP script
    String payload = client.readStringUntil('\n'); 
    Serial.println("Payload from Server: " + payload);
    
    if (!client.connected()) {
      Serial.println(F("Disconnect"));
      client.stop();
    }
  } else {
    Serial.println(F("Connection failed to remote server!"));
  }
}

// --- Main Program Functions ---

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_AP_STA); // Set to STA (Station) mode for network operation

  // Initialize Relay Pins: Set as OUTPUT and drive HIGH (Default: Relays OFF for Active-LOW modules)
  pinMode(32, OUTPUT);
  pinMode(33, OUTPUT);
  digitalWrite(32, HIGH); 
  digitalWrite(33, HIGH);
  
  chip_id(); // Get the unique ID of the ESP32

#if defined(ESP8266)
  Ethernet.init(4); // NodeMCU D2 (GPIO 4) for CS
#else
  Ethernet.init(5); // ESP32 GPIO 5 for CS (Chip Select for ENC28J60)
#endif

  Serial.println(F("Starting Ethernet Relay Controller..."));
  
  // Read MAC address from the ESP32's WiFi SoftAP (more reliable than a hardcoded MAC)
  esp_read_mac(mak, ESP_MAC_WIFI_SOFTAP); 
  
  // 1. Attempt DHCP (uses 6000ms timeout for MAC discovery, 4000ms for DHCP)
  if (Ethernet.begin(mak, 6000, 4000) == 0) {
    Serial.println(F("Failed to configure Ethernet using DHCP."));
    // 2. Fallback to Static IP
    Serial.println(F("Attempting connection with Static IP..."));
    Ethernet.begin(mak, ip);
    ethernetConfigured = false;
    ethernetConTime = millis();
    Serial.print(F("Static IP: "));
    Serial.println(ip);
  } else {
    // DHCP Success
    Serial.print(F("DHCP Successful! Local IP: "));
    Serial.println(Ethernet.localIP());
    
    // Initialize mDNS (Allows access via http://esp32.local)
    if (!MDNS.begin("esp32")) {
      Serial.println(F("Error starting mDNS"));
    } else {
      Serial.println(F("mDNS service started at: http://esp32.local"));
    }
    
    sendData(); // Send device information to the remote server
  }
  
  server1.begin(); // Start the local TCP web server on port 80
  Serial.println(F("Local TCP web server started on port 80."));

  // Add HTTP service to MDNS-SD (Service Discovery)
  MDNS.addService("http", "tcp", 80);
}

void loop() {
  webInt(); // Handle incoming client requests for the web interface
  // NOTE: You might want to call sendData() periodically here instead of just once in setup()
}