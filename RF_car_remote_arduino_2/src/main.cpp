/*
  Revised version of RF_car_remote_arduino_2. Controller format was changed for
  simplicity, now only 2 push buttons and 2-axis joystick transmitted via nRF24L01

  Created 9/11/2025 
    by Carson Kajioka
*/

#include <Arduino.h>
#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

const int JOYSTICKX = 0; 
const int JOYSTICKY = 1; 
const int BUTTONLIGHTS = 3; 
const int BUTTONBUZZER = 4; 

const int CE = 8;
const int CSN = 9;

int boot_tries = 0;

unsigned long lastSerialUpdate = 0; // program start time 0s
const unsigned long SerialPrintSpeed = 500; // 500ms

RF24 radio(CE,CSN); // CE, CSN 
const byte address[6] = "10101"; // radio channel

struct PacketData {
  uint16_t joystickX;
  uint16_t joystickY;
  byte buttonLights;
  byte buttonBuzzer;
};
PacketData data;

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
  radio.openWritingPipe(address);
  radio.stopListening(); // set to receiver (TX)

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("Radio Activated");

  pinMode(JOYSTICKX, INPUT);
  pinMode(JOYSTICKY, INPUT);
  pinMode(BUTTONLIGHTS, INPUT_PULLUP); 
  pinMode(BUTTONBUZZER, INPUT_PULLUP); 
}



void loop() {

  // write data
  data.joystickX = analogRead(JOYSTICKX);
  data.joystickY = analogRead(JOYSTICKY);
  data.buttonLights = digitalRead(BUTTONLIGHTS);
  data.buttonBuzzer = digitalRead(BUTTONBUZZER);


  // monitor debug
  unsigned long millisValue = millis();
  if(millisValue - lastSerialUpdate >= SerialPrintSpeed){
    lastSerialUpdate = millisValue;
    Serial.println("Broadcasting Data:");
    printData();
    Serial.print("\n");
  }

  radio.write(&data, sizeof(PacketData));
  delay(10);
}
