/*
  Revised version of RF_car. Sonic sensor [temporarily] removed for 
  streamedlined development and design simplicity. Intended features include, 
  wireless control (nRF24l01) toggleable headlights (LEDs), horn (buzzer), 
  steering (SG90 servo), and throttle control (forward and reverse via 
  dc motor and L293D IC). Intended received data from 2 push buttons and
  2 axis joystick.

  Transmittal capability, lights, and buzzer all tested functional. Motor and
  servo function still unresolved. Issues suspected to be from battery power 
  limitations but also potentially timer interference in the code.

  Created 9/11/2025 
    by Carson Kajioka
  Edited 9/12/2025 
    by Carson Kajioka
  Edited 9/16/2025 
    by Carson Kajioka   
*/

#include <Arduino.h>
#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <ESP32Servo.h>

// simple pins
const int BUZZER = 21;
const int LIGHTS = 22;

// motor pins
const int MOTOR_EN = 26; 
const int MOTOR_DIR1 = 27; 
const int MOTOR_DIR2 = 14; 

// servo pin
const int SERVO = 25;

// radio pins
const int CE = 16; 
const int CSN = 17;

// motor pwm values
const int PWMCHANNEL = 0; 
const int FREQ = 5000; 
const int RES_BITS = 10; 

RF24 radio(CE,CSN); // CE, CSN 
Servo servo;
const byte address[6] = "10101"; // radio channel

struct PacketData {
  uint16_t joystickX;
  uint16_t joystickY;
  byte buttonLights;
  byte buttonBuzzer;
};
PacketData data {512, 512, 1, 1}; // set default neutral values

// debug variables
unsigned long lastSerialUpdate = 0; // program start time 0s
const unsigned int SerialPrintSpeed = 500; // 500ms
bool connectionFlag = false;

// timeout variables
unsigned long lastRadioConnection = 0;
const unsigned timeout = 2000; // 2000ms
bool timeoutFlag = false;

// hardware variables
int boot_tries = 0;
int light_state = LOW;
int last_light_state = LOW;
int throttle;
int raw_servo;
int servo_snap;
int last_servo = 90;
const int deadzone = 5;

void printData() {
  Serial.print("X: ");
  Serial.println(data.joystickX);
  Serial.print("Y: ");
  Serial.println(data.joystickY);
  Serial.print("LIGHT: ");
  Serial.println(data.buttonLights);
  Serial.print("BUZZER: ");
  Serial.println(data.buttonBuzzer);
}


void setup() {
  Serial.begin(115200);

  // radio startup
  while(!radio.begin()){
    if(boot_tries >= 10){
      Serial.print("Radio unavaliable, check hardware\n");
    while(1){}
    }
    Serial.print("Radio boot failed (");
    Serial.print(boot_tries);
    Serial.print("), retrying...\n");
    delay(3000);
    boot_tries++;
  }
  
  radio.setPALevel(RF_PWR_LOW);
  radio.openReadingPipe(0, address); 
  radio.startListening(); // set to receiver (RX)

  // board radio indicator
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("Radio Activated");

  // set pins
  pinMode(BUZZER, OUTPUT);
  pinMode(LIGHTS, OUTPUT);
  pinMode(SERVO, OUTPUT);
  pinMode(MOTOR_EN, OUTPUT);
  pinMode(MOTOR_DIR1, OUTPUT);
  pinMode(MOTOR_DIR2, OUTPUT);


  // motor setup & pwm to pin link
  ledcSetup(PWMCHANNEL, FREQ, RES_BITS);
  ledcAttachPin(MOTOR_EN, PWMCHANNEL);
  servo.attach(SERVO);

  digitalWrite(MOTOR_DIR1, LOW);
  digitalWrite(MOTOR_DIR2, LOW);
  ledcWrite(PWMCHANNEL, 0);

  // default values
  data.joystickX = 512;
  data.joystickY = 512;
  data.buttonLights = 1;
  data.buttonBuzzer = 1;
}



void loop() {
  unsigned long millisValue = millis();

  // check if radio is healthy and data is avaliable
  if(radio.isChipConnected() && radio.available()){
    radio.read(&data, sizeof(PacketData)); // reads data
    lastRadioConnection = millis();
    connectionFlag = true;
    timeoutFlag = false;
  }

  else {
    if (millisValue - lastRadioConnection >= timeout) {
      // timout condition met: set to default values
      if(!timeoutFlag){
        data.joystickX = 512;
        data.joystickY = 512;
        data.buttonLights = 1;
        data.buttonBuzzer = 1;
        connectionFlag = false;
        timeoutFlag = true;
      }
    }
  }

  // horn
  digitalWrite(BUZZER, !data.buttonBuzzer);

  // toggle lights
  if(data.buttonLights == LOW && last_light_state == HIGH){
    light_state = !light_state;
    digitalWrite(LIGHTS, light_state);
  }
  last_light_state = data.buttonLights;

  
  // steering
  raw_servo = map(data.joystickX, 0, 1023, 60, 120);
  servo_snap = ((raw_servo + 5) / 10) * 10;
  if (abs(raw_servo - last_servo) > deadzone){
    last_servo = servo_snap;
    servo.write(last_servo);
  }

  // throttle
  if(data.joystickY > 500){       // forward
    digitalWrite(PWMCHANNEL, HIGH);
    digitalWrite(MOTOR_DIR1, HIGH);
    digitalWrite(MOTOR_DIR2, LOW);
  }
  else if(data.joystickY < 500){  // reverse
    digitalWrite(PWMCHANNEL, LOW);
    digitalWrite(MOTOR_DIR1, LOW);
    digitalWrite(MOTOR_DIR2, HIGH);
  }
  else{                           // stop
    digitalWrite(PWMCHANNEL, 0); 
    digitalWrite(MOTOR_DIR1, LOW);
    digitalWrite(MOTOR_DIR2, LOW);
  }
  
  // Serial Monitor Update
  if(millisValue - lastSerialUpdate >= SerialPrintSpeed){
    lastSerialUpdate = millisValue;
    if(connectionFlag){
      Serial.println("Received Data:");
      printData();
      Serial.print("\n");
    }
    else{
      Serial.println("No Signal");
    }
  }
}
