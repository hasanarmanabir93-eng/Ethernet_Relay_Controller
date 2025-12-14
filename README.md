# ⚡ ESP32 Ethernet Relay Controller & Logger (ENC28J60)

This project allows an **ESP32** microcontroller, connected via an **ENC28J60 Ethernet module**, to function as both a Web Server and a Web Client.

### Core Functionality
1.  **Web Server:** Hosts a local webpage on port 80 for manual ON/OFF/Restart control of two relays (GPIO 32 & 33).
2.  **Web Client:** Executes an HTTP POST request on startup to log device details (IP, Chip ID, etc.) to a remote PHP server.

## 🛠️ Hardware Requirements and Pinout

This project is configured specifically for the **ENC28J60 Ethernet Module** using the `EthernetENC.h` library, with the following **SPI and Relay Pinout** on the ESP32:

| Component | ESP32 Pin (GPIO) | Notes |
| :--- | :--- | :--- |
| **Ethernet CS (Chip Select)** | **5** | Defined by `Ethernet.init(5);` |
| Ethernet SCK | 18 | Standard SPI Pin |
| Ethernet MISO | 19 | Standard SPI Pin |
| Ethernet MOSI | 23 | Standard SPI Pin |
| **Relay 1 Control** | **32** | Output Pin (Typically Active-LOW) |
| **Relay 2 Control** | **33** | Output Pin (Typically Active-LOW) |



## ⚙️ Configuration (Edit `ESP32-Ethernet-Relay-Logger.ino`)

The code uses placeholder values that **must be changed** to match your specific network and server setup.

| Variable | Placeholder Value | Description |
| :--- | :--- | :--- |
| `ip` | `192, 168, 1, 115` | **Static IP Address** used as a DHCP fallback. Must be free on your network. |
| `server` / `host` | `"192.168.1.100"` | **IP Address or Domain** of your remote server hosting `device_log.php`. |
| `apiKeyValue` | `"YOUR_API_KEY_HERE"` | **Security Key** used to authenticate the device with your remote server. |
| `ota_id` / `ota_password` | `"your_ota_user"`, `"your_ota_pass"` | Credentials for the (currently commented-out) **Ethernet OTA** feature. |
| `phpLocation` | `"/device_log.php"` | The path to your remote logging script. |

## 🚀 Key Features

### 1. Web Server Control (`webInt()` function)

Once connected, you can access the relay control panel via a browser at the device's IP address (printed in the Serial Monitor) or the mDNS address: `http://esp32.local`.

**Available Commands:**

| Command | Action (Assuming Active-LOW Relays) |
| :--- | :--- |
| `/?button1on` | Sets GPIO 32 **LOW** (Relay 1 ON) |
| `/?button1off` | Sets GPIO 32 **HIGH** (Relay 1 OFF) |
| `/?button1restart` | Cycle Relay 1 (ON for 10s, then OFF) |
| `/?button2on` | Sets GPIO 33 **LOW** (Relay 2 ON) |
| `/?button2off` | Sets GPIO 33 **HIGH** (Relay 2 OFF) |
| `/?button2restart` | Cycle Relay 2 (ON for 10s, then OFF) |

### 2. Remote Logging Client (`sendData()` function)

The device initiates a single **HTTP POST** request upon successful network connection to the configured server.

**The POST Request body contains the following data (URL-encoded):**
* `api_key`
* `device_id` (ESP32 Chip ID)
* `device_ip` (Current local IP)
* `router_ssid` (Placeholder: `na`)
* `router_password` (Placeholder: `na`)
* `ota_id` (Placeholder: `na`)
* `ota_password` (Placeholder: `na`)

## 📄 Remote Server Example (`server/device_log.php`)

You need a remote server set up to receive this data. Create a folder named `server` in your GitHub repo and add this file:

```php
<?php
// PHP Script: device_log.php
// Expected API Key (MUST match the key in the ESP32 code!)
$expected_api_key = "YOUR_API_KEY_HERE"; 

if ($_SERVER["REQUEST_METHOD"] == "POST") {
    
    // Validate the API Key
    if (isset($_POST["api_key"]) && $_POST["api_key"] == $expected_api_key) {
        
        // Retrieve data sent from the ESP32
        $device_id = isset($_POST["device_id"]) ? htmlspecialchars($_POST["device_id"]) : "UNKNOWN_ID";
        $device_ip = isset($_POST["device_ip"]) ? htmlspecialchars($_POST["device_ip"]) : "UNKNOWN_IP";
        $timestamp = date("Y-m-d H:i:s");
        
        // Log the entry (e.g., to a plain text file)
        $log_file = "device_log.txt";
        $log_entry = "[$timestamp] ID: $device_id, IP: $device_ip\n";
        file_put_contents($log_file, $log_entry, FILE_APPEND);

        // Send a successful response back to the ESP32
        header("HTTP/1.1 200 OK");
        echo "Log Success"; 
        
    } else {
        // Invalid Key Response
        header("HTTP/1.1 403 Forbidden");
        echo "Error: Invalid API Key";
    }
} else {
    // Method Not Allowed Response
    header("HTTP/1.1 405 Method Not Allowed");
    echo "Error: Only POST method is allowed.";
}
?>