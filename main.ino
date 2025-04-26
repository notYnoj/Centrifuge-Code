#include <LiquidCrystal_I2C.h>
#include "SoftwareSerial.h"
#include "DFRobotDFPlayerMini.h"

LiquidCrystal_I2C lcd(0x27, 16, 2);
const int motor_PIN = 5;
const int sensor_PIN = 7;
const unsigned long speed_measurement_interval = 1000;
const int max_RPM = 2500;
const int min_RPM = 0;
const double kp = .7;
const int maxOutput = 255, minOutput = 0;
int constrainedOutput = 0;

long stopTime;
long runTime = 0;
volatile int rotation_count = 0;

unsigned long previousMillis = 0;
int measured_RPM = 0;
int desired_RPM = 0;
#define WAITINGRPM 0
#define WAITINGTIME 1
#define READY 2
#define ON 3

int state;
void setup() {
lcd.init(); // Initialize the lcd
lcd.backlight();
lcd.setCursor(0, 0);
pinMode(motor_PIN, OUTPUT);
pinMode(sensor_PIN, INPUT_PULLUP);
Serial.begin(9600);
attachInterrupt(digitalPinToInterrupt(sensor_PIN), counter, FALLING);
state = WAITINGRPM;
//initial settings
}
void loop() {
if (state == WAITINGRPM) {
lcd.clear();
lcd.setCursor(0,0);
lcd.print("Input desired");
lcd.setCursor(0,1);
lcd.print("speed");
Serial.println("Input desired speed");
while (Serial.available() == 0) {
}
desired_RPM = Serial.parseInt();
Serial.read();
if (desired_RPM > max_RPM && desired_RPM < min_RPM) {
lcd.clear();
lcd.setCursor(0,0);
lcd.print("DESIRED SPEED");
lcd.setCursor(0,1);

lcd.print("OUT OF RANGE!");
Serial.println("DESIRED SPEED OUT OF RANGE!");
} else {
lcd.clear();
lcd.setCursor(0,0);
lcd.print("Set RPM: ");
lcd.setCursor(0,1);
lcd.print(desired_RPM);
Serial.print("Set RPM: ");
Serial.println(desired_RPM);
state = WAITINGTIME;
}
}
if (state == WAITINGTIME){
lcd.clear();
lcd.setCursor(0,0);
lcd.print("Input desired");
lcd.setCursor(0,1);
lcd.print("time (seconds)");
Serial.println("Input desired time (seconds)");
while (Serial.available() == 0){
}
runTime = Serial.parseInt() * 1000;
Serial.read();
if (runTime <= 0) {
lcd.clear();
lcd.setCursor(0, 1);
lcd.print("ENTER VALID TIME");
Serial.println("ENTER VALID TIME");
}
else {
lcd.clear();
lcd.setCursor(0,0);
lcd.print("Set Time (ms): ");
Serial.print("Set Time (ms): ");
lcd.setCursor(0, 1);
lcd.print(runTime);
Serial.println(runTime);
state = READY;
}
}
if (state == READY) {

lcd.clear();
lcd.setCursor(0,0);
lcd.print("Ready to start?");
lcd.setCursor(0,1);
lcd.print("(y/n): ");
Serial.print("\nReady to start? (y/n): ");
// wait for start command
while (Serial.available() == 0) {
}
String command = Serial.readStringUntil("\n");
if (command == "y"){
startMotor();
}
else if (command == "n"){
state = WAITINGRPM;
}
}
if (state == ON) {
unsigned long currentMillis = millis();
// if measurement should be taken
if (currentMillis - previousMillis >= speed_measurement_interval) {
measured_RPM = ((rotation_count) * 60)/((currentMillis - previousMillis)/1000);
previousMillis = currentMillis;
Serial.print("Measured RPM: ");
Serial.println(measured_RPM);
lcd.clear();
lcd.setCursor(0, 0);
lcd.print("Measured RPM: ");
lcd.print(measured_RPM);
rotation_count = 0;
int rpm_error = desired_RPM - measured_RPM;
int proportional_error = kp * rpm_error;
constrainedOutput = constrain(constrainedOutput + proportional_error, minOutput,
maxOutput);
Serial.print("PWM output: ");
Serial.println(constrainedOutput);
lcd.setCursor(0,1);
lcd.print("PWM output: ");
lcd.print(constrainedOutput);
analogWrite(motor_PIN, constrainedOutput);
}

// if motor should turn off
if (currentMillis > stopTime) {
stopMotor();
lcd.clear();
lcd.setCursor(0, 0);
lcd.print("Centrifuge done");
lcd.setCursor(0,1);
lcd.print(":3");
Serial.println("Centrifuge done :3");
}
// Check for emergency stop
if (Serial.available() > 0) {
String command = Serial.readStringUntil('\n');
if (command == "stop" || command == "Stop" || command == "STOP") {
stopMotor();
lcd.clear();
lcd.setCursor(0, 0);
lcd.print("E-Break! What");
lcd.setCursor(0,1);
lcd.print("happened queen?");
Serial.println("E-Break! What happened queen? :(");
return;
}
else {
lcd.clear();
lcd.setCursor(0,0);
lcd.print("Invalid Operation");
lcd.setCursor(0,1);
lcd.print("Try again mama!");
Serial.println("Invalid Operation. Try again mama!");
return;
}
}
}
}

void counter() {
  rotation_count++;
}
void startMotor() {
  state = ON;
  previousMillis = millis();
  stopTime = previousMillis + runTime;
  constrainedOutput = 0;
}
void stopMotor() {
  digitalWrite(motor_PIN, LOW);
  state = WAITINGRPM;
}
