#include <esp_now.h>
#include <WiFi.h>

// REPLACE WITH THE MAC Address of your MASTER (Device 1)
uint8_t broadcastAddress[] = {0xec,0xe3,0x34,0xd1,0x83,0xf8};

// Structure to receive data (Must match Master's send structure)
typedef struct struct_receive {
    float values[5];
} struct_receive;

// Structure to send data back (Must match Master's receive structure)
typedef struct struct_send {
    float average;
    float maxVal;
    float minVal;
} struct_send;

struct_receive incomingData;
struct_send resultsToSend;

esp_now_peer_info_t peerInfo;

// Callback when data is received
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingBytes, float len) {
  memcpy(&incomingData, incomingBytes, sizeof(incomingData));
  
  Serial.print("Array Received: ");
  
  // Initialize variables for calculation
  float sum = 0;
  float currentMax = incomingData.values[0];
  float currentMin = incomingData.values[0];

  // Loop through the 5 values
  for (int i = 0; i < 5; i++) {
    int val = incomingData.values[i];
    Serial.print(val); Serial.print(" ");
    
    // Sum for average
    sum += val;

    // Find Max
    if (val > currentMax) currentMax = val;

    // Find Min
    if (val < currentMin) currentMin = val;
  }
  Serial.println();

  // Prepare results
  resultsToSend.average = sum / 5.0;
  resultsToSend.maxVal = currentMax;
  resultsToSend.minVal = currentMin;

  // Send results back to Master
  esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *) &resultsToSend, sizeof(resultsToSend));
  
  if (result == ESP_OK) {
    Serial.println("Results calculated and sent back to Master.");
  } else {
    Serial.println("Error sending response.");
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Register Receive Callback
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));
  
  // Register Peer (Master) so we can send data back
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }
}

void loop() {
  // Nothing needed here, everything happens in the callback
}