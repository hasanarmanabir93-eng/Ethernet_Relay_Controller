<?php
// PHP Script: device_log.php
// This script receives POST data from the ESP32 and logs it to a file.

// 1. Define the Expected API Key (Must match the one in your ESP32 code)
$expected_api_key = "tPmA3j7F9"; 

// 2. Check if the request method is POST
if ($_SERVER["REQUEST_METHOD"] == "POST") {
    
    // Check if the API Key is provided and matches
    if (isset($_POST["api_key"]) && $_POST["api_key"] == $expected_api_key) {
        
        // --- Data Retrieval ---
        $device_id = isset($_POST["device_id"]) ? $_POST["device_id"] : "UNKNOWN_ID";
        $device_ip = isset($_POST["device_ip"]) ? $_POST["device_ip"] : "UNKNOWN_IP";
        $timestamp = date("Y-m-d H:i:s");
        
        // --- Logging to a File ---
        $log_file = "device_log.txt";
        $log_entry = "[$timestamp] ID: $device_id, IP: $device_ip\n";
        
        // Append the new log entry to the file
        file_put_contents($log_file, $log_entry, FILE_APPEND);

        // --- Respond to the ESP32 Client ---
        // This is the "Payload" the ESP32 Serial Monitor will print
        echo "Log Success"; 
        
    } else {
        // API Key is missing or incorrect
        header("HTTP/1.1 403 Forbidden");
        echo "Error: Invalid API Key";
    }
} else {
    // Not a POST request
    header("HTTP/1.1 405 Method Not Allowed");
    echo "Error: Only POST method is allowed.";
}
?>