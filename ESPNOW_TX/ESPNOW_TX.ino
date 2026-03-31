#include <esp_now.h>
#include <WiFi.h>
#include <string.h>

typedef struct struct_message {
    int16_t speed; //-255 -> 255, backwards -> forwards
    int16_t rot;   //-255 -> 255, left -> right

} struct_message;

struct_message incomingReadings;

struct_message toSend;

// receiver mac address 
uint8_t broadcastAddress[] = {0xE0, 0x8C, 0xFE, 0x59, 0x95, 0x64};

//stores success messages
String success;

esp_now_peer_info_t peerInfo;

// Callback when data is sent
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("\r\nLast Packet Send Status:\t");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
  if (status ==0){
    success = "Delivery Success :)";
    digitalWrite(2, HIGH);
  }
  else{
    success = "Delivery Fail :(";
    digitalWrite(2, LOW);
  }
}

// Callback when data is received
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  memcpy(&incomingReadings, incomingData, sizeof(incomingReadings));
  Serial.print("Bytes received: ");
  Serial.println(len);
}

void setup() {
  Serial.begin(115200);

  //=======================
  // initialize ESP-NOW
  //=======================

  // Set device as a Wi-Fi Station
  WiFi.mode(WIFI_STA);

  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  //register datasent callback
  esp_now_register_send_cb(esp_now_send_cb_t(OnDataSent));

  // Register peer
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;

  // Add peer        
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }
  // Register for a callback function that will be called when data is received
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));

  //=======================
  // end initialize ESP-NOW
  //=======================

  //setup message to send
  toSend.speed = -255;
  toSend.rot = 0;

  //led pin
  pinMode(2, OUTPUT);

}



void loop() {
  // put your main code here, to run repeatedly:

  toSend.speed++;
  if(toSend.speed > 255){
    toSend.speed = -255;
  }

  toSend.rot-=20;
  if(toSend.rot < -255){
    toSend.rot = 255;
  }


  esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *) &toSend, sizeof(toSend));

  if (result == ESP_OK) {
    Serial.println("Sent with success");
  }
  else {
    Serial.println("Error sending the data");
  }

  //send data at 10hz
  delay(100);

}
