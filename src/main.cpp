#include <OneWire.h>
#include <DallasTemperature.h>
#include "DHT.h"
#include <ESP32Servo.h>

#define ONE_WIRE_BUS 4  // Assumed pin for DS18B20 data (OneWire bus), as it's a common choice and not used in other connections
#define DHT_PIN 5
#define DHT_TYPE DHT22
#define SERVO_PIN 13
#define STEP_PIN 12
#define DIR_PIN 14
#define TRIG1 15
#define ECHO1 16
#define TRIG2 17
#define ECHO2 18
#define GAS_PIN 33
#define GAS_THRESHOLD 2000  // Arbitrary threshold for "high" MQ value; adjust as needed
#define STEP_INTERVAL 500  // Microseconds between stepper pulses for speed control
#define SERVO_INTERVAL 15  // Milliseconds between servo position updates for sweep
#define READ_INTERVAL 1000  // Milliseconds between sensor reads and prints

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
DHT dht(DHT_PIN, DHT_TYPE);
Servo servo;  // Use ESP32Servo for compatibility with ESP32

float lastTemp = 0.0;
int distance1 = 0;
int distance2 = 0;
int gasValue = 0;

unsigned long lastReadTime = 0;
unsigned long lastStepTime = 0;
unsigned long lastServoTime = 0;

int servoPos = 0;
int servoDir = 1;  // 1 for increasing, -1 for decreasing

void setup() {
  Serial.begin(9600);
  sensors.begin();
  dht.begin();  // Included as per required libraries, though not used in logic
  servo.attach(SERVO_PIN);
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  digitalWrite(DIR_PIN, HIGH);  // Set direction (change to LOW for opposite direction)
  pinMode(TRIG1, OUTPUT);
  pinMode(ECHO1, INPUT);
  pinMode(TRIG2, OUTPUT);
  pinMode(ECHO2, INPUT);
  // Note: A4988 ENABLE pin not connected; assuming enabled in simulation
  // RESET and SLEEP tied; assuming high/active in simulation
}

void loop() {
  unsigned long currentTime = millis();
  unsigned long currentMicros = micros();

  // Read sensors periodically
  if (currentTime - lastReadTime >= READ_INTERVAL) {
    lastReadTime = currentTime;

    // Read DS18B20 temperature
    sensors.requestTemperatures();
    lastTemp = sensors.getTempCByIndex(0);
    if (lastTemp == -127.00) {
      Serial.println("Error reading temperature");
      lastTemp = 0;  // Fallback
    }

    // Read ultrasonic1
    digitalWrite(TRIG1, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG1, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG1, LOW);
    long duration1 = pulseIn(ECHO1, HIGH, 30000);  // Timeout to avoid blocking
    distance1 = duration1 / 58.2;

    // Read ultrasonic2
    digitalWrite(TRIG2, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG2, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG2, LOW);
    long duration2 = pulseIn(ECHO2, HIGH, 30000);
    distance2 = duration2 / 58.2;

    // Read MQ gas sensor
    gasValue = analogRead(GAS_PIN);

    // Print MQ status and final sonar value
    if (gasValue > GAS_THRESHOLD) {
      Serial.print(gasValue);
      Serial.print("fermentation ongoing");
    } else {
      Serial.print(gasValue);
      Serial.print("fermentation off");
    }
    Serial.print(" | Final sonar: ");
    Serial.print(distance2);
    Serial.println(" cm");
  }

  // Stepper control: run continuously if temp > 100
  if (lastTemp > 100) {
    if (currentMicros - lastStepTime >= STEP_INTERVAL) {
      lastStepTime = currentMicros;
      digitalWrite(STEP_PIN, HIGH);
      delayMicroseconds(2);  // Short pulse
      digitalWrite(STEP_PIN, LOW);
    }
  }

  // Servo control: sweep continuously if sonar1 < 20
  if (distance1 < 20) {
    if (currentTime - lastServoTime >= SERVO_INTERVAL) {
      lastServoTime = currentTime;
      servoPos += servoDir;
      if (servoPos >= 180) {
        servoDir = -1;
      } else if (servoPos <= 0) {
        servoDir = 1;
      }
      servo.write(servoPos);
    }
  } else {
    // Optional: hold position when not running, e.g., servo.write(90);
    servo.write(90);
  }
}