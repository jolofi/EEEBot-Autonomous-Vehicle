#include <esp_now.h>
#include <WiFi.h>

// REPLACE WITH THE MAC Address of your SLAVE (Device 2)
uint8_t broadcastAddress[] = {0x78,0x42,0x1c,0x2d,0x3e,0xf4};

// Structure to send data (Array of 5 integers)
typedef struct struct_send {
    int values[5];
} struct_send;

// Structure to receive data (Calculated results)
typedef struct struct_receive {
    float average;
    int maxVal;
    int minVal;
} struct_receive;

struct_send myData;
struct_receive incomingData;

esp_now_peer_info_t peerInfo;

// Callback when data is received (The results from Slave)
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingBytes, int len) {
  memcpy(&incomingData, incomingBytes, sizeof(incomingData));
  
  Serial.println("\n--- Results Received from Slave ---");
  Serial.print("The Average is: ");
  Serial.println(incomingData.average);
  Serial.print("The Maximum Value is: ");
  Serial.println(incomingData.maxVal);
  Serial.print("The Minimum Value is: ");
  Serial.println(incomingData.minVal);
  Serial.println("-----------------------------------");
}

// Callback when data is sent (Confirmation)
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  // Optional: print status if needed
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Register callbacks - FIXED LINE BELOW
  esp_now_register_send_cb(esp_now_send_cb_t(OnDataSent));
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));

  // Register Peer
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }
}

void loop() {
  // Define the 5 values here (Positive and Negative)
  myData.values[0] = 1017.7;
  myData.values[1] = -5;
  myData.values[2] = 25;
  myData.values[3] = -15;
  myData.values[4] = 40;

  Serial.println("Sending array to Slave...");
  
  // Send the array
  esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
  
  if (result != ESP_OK) {
    Serial.println("Error sending data");
  }

  delay(5000); // Send every 5 seconds
}