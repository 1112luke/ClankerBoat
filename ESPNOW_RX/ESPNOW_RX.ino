//esp-now
#include <esp_now.h>
#include <WiFi.h>
#include <string.h>

//bno055
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include <utility/imumaths.h>

//dc motor pin definitions
#define M1_EN 14
#define M1_DIR_1 12
#define M1_DIR_2 13
#define M2_EN 33
#define M2_DIR_1 26
#define M2_DIR_2 25
#define PWR_3V3 27

//stepper. pin definitions
#define STEP_EN 18
#define STEP_DIR 5
#define STEP_PULSE 4

#define LED 2

//setup timer for stepper
hw_timer_t *Timer0_Cfg = NULL;
void IRAM_ATTR Timer0_ISR()
{
    digitalWrite(LED, !digitalRead(LED));
    digitalWrite(STEP_PULSE, !digitalRead(STEP_PULSE));
}

//setup bno055
Adafruit_BNO055 bno = Adafruit_BNO055(55, 0x28, &Wire);

typedef struct struct_message {
    int16_t speed; //-255 -> 255, backwards -> forwards
    int16_t rot;   //-255 -> 255, left -> right
} struct_message;

struct_message incomingReadings;

//stores success messages
String success;

esp_now_peer_info_t peerInfo;

//motor control
void setMotors(int16_t s, int16_t rot){
  int m1_curr = s - rot;
  int m2_curr = s + rot;

  m1_curr = constrain(m1_curr, -255, 255);
  m2_curr = constrain(m2_curr, -255, 255);

  Serial.println(m2_curr);

  //set directions
  if(m1_curr < 0){
    digitalWrite(M1_DIR_1, HIGH);
    digitalWrite(M1_DIR_2, LOW);
  }else{
    digitalWrite(M1_DIR_1, LOW);
    digitalWrite(M1_DIR_2, HIGH);
  }
  if(m2_curr < 0){
    digitalWrite(M2_DIR_1, HIGH);
    digitalWrite(M2_DIR_2, LOW);
  }else{
    digitalWrite(M2_DIR_1, LOW);
    digitalWrite(M2_DIR_2, HIGH);
  }

  //set speed
  analogWrite(M1_EN, abs(m1_curr));
  analogWrite(M2_EN, abs(m2_curr));

}

// Callback when data is received
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  memcpy(&incomingReadings, incomingData, sizeof(incomingReadings));
  //Serial.print("Bytes received: ");
  //Serial.println(len);

  //set motors
  setMotors(incomingReadings.speed, incomingReadings.rot);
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

  // Register for a callback function that will be called when data is received
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));

  //=======================
  // end initialize ESP-NOW
  //=======================

  //initialize BNO055
  Wire.begin(21, 22);

  /* Initialise the sensor */
  if (!bno.begin())
  {
    /* There was a problem detecting the BNO055 ... check your connections */
    Serial.print("Ooops, no BNO055 detected ... Check your wiring or I2C ADDR!");
    while (1);
  }

  //initialize motor pins
  pinMode(M1_EN, OUTPUT);
  pinMode(M1_DIR_1, OUTPUT);
  pinMode(M1_DIR_2, OUTPUT);
  pinMode(M2_EN, OUTPUT);
  pinMode(M2_DIR_1, OUTPUT);
  pinMode(M2_DIR_2, OUTPUT);
  //initialize motor logic power
  pinMode(PWR_3V3, OUTPUT);
  digitalWrite(PWR_3V3, HIGH);

  //initialize stepper outputs
  pinMode(STEP_EN, OUTPUT);
  pinMode(STEP_DIR, OUTPUT);
  pinMode(STEP_PULSE, OUTPUT);
  digitalWrite(STEP_EN, LOW);
  digitalWrite(STEP_DIR, LOW);
  digitalWrite(STEP_PULSE, LOW);

  pinMode(LED, OUTPUT);

  //initialize hardware timer
  Timer0_Cfg = timerBegin(1000000); //1 us per tick
  timerAttachInterrupt(Timer0_Cfg, &Timer0_ISR);

  delay(1000);
}

float count = 0;

void loop() {
  //bno055
  double orientation = BNO_getOrientation();

  //set stepper speed
  setStepperSpeed(map(orientation*100, -9000, 9000, -255, 255));

  //get this data automatically from esp-now
  Serial.print("SPEED: ");
  Serial.println(incomingReadings.speed);
  Serial.print("ROTATION: ");
  Serial.println(incomingReadings.rot);


  //setStepperSpeed(sin(count)*255);
  //count += 0.01;

  //whole system runs at 100 hz
  delay(10);
};

void setStepperSpeed(int s){

  Serial.print("Set stepper speed: ");
  Serial.println(s);

  //set stepper speed between -255 and 255

  if(s < 0){
    digitalWrite(STEP_DIR, LOW);
  }else{
    digitalWrite(STEP_DIR, HIGH);
  }

  int target_freq = map(abs(s), 1, 255, 100, 10000);

  int timer_tick = 1000000 / target_freq;
  //set stepper speed
  timerAlarm(Timer0_Cfg, timer_tick, true, 0);

}

double BNO_getOrientation(){
  sensors_event_t orientationData;

  bno.getEvent(&orientationData, Adafruit_BNO055::VECTOR_EULER);

  return orientationData.orientation.z;

}


