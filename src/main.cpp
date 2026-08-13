/**
 * @file main.cpp
 * @brief Smart Parking System Firmware (PlatformIO)
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// ==========================================
// CONFIGURATION CONSTANTS & PIN ALLOCATIONS
// ==========================================
#define NUM_SLOTS           4
#define DISTANCE_THRESHOLD  15.0   // Distance threshold in cm
#define SOUND_SPEED         0.0343 // Speed of sound in cm/microsecond

// I2C Display Configuration (Address 0x27, 16 Columns, 2 Rows)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Servo Gate Actuator
Servo barrierGate;
#define SERVO_PIN           11
#define GATE_OPEN_ANGLE     90
#define GATE_CLOSED_ANGLE   0

// Acoustic Alert Pin
#define BUZZER_PIN          A3

// Pin Mapping Structure
struct SlotHardware {
  uint8_t trigPin;
  uint8_t echoPin;
  uint8_t greenLedPin;
  uint8_t redLedPin;
};

// Hardware Array Mapping matching diagram.json
const SlotHardware slots[NUM_SLOTS] = {
  {2,  3,  10, 4},   // Slot 1: Trig=D2, Echo=D3, Green=D10, Red=D4
  {5,  6,  12, 7},   // Slot 2: Trig=D5, Echo=D6, Green=D12, Red=D7
  {8,  9,  A0, A1},  // Slot 3: Trig=D8, Echo=D9, Green=A0, Red=A1
  {13, A2, A4, A5}   // Slot 4: Trig=D13, Echo=A2, Green=A4, Red=A5
};

// Global State Variables
float slotDistances[NUM_SLOTS];
bool  slotOccupied[NUM_SLOTS];
uint8_t availableSlots = NUM_SLOTS;

// ==========================================
// FUNCTION PROTOTYPES (Required for PlatformIO)
// ==========================================
float readUltrasonicDistance(uint8_t trigPin, uint8_t echoPin);
void processParkingLogic();
void updateLEDIndicators();
void updateDisplayOutput();
void updateAlertsAndActuators();
void sendDataToUI();

// ==========================================
// MAIN SETUP
// ==========================================
void setup() {
  Serial.begin(115200);

  // Initialize LCD Display
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(" Smart Parking ");
  lcd.setCursor(0, 1);
  lcd.print("  System v1.0  ");
  delay(1500);
  lcd.clear();

  // Initialize Actuators & Alerts
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  
  barrierGate.attach(SERVO_PIN);
  barrierGate.write(GATE_OPEN_ANGLE);

  // Initialize Sensor & LED Pins
  for (uint8_t i = 0; i < NUM_SLOTS; i++) {
    pinMode(slots[i].trigPin, OUTPUT);
    pinMode(slots[i].echoPin, INPUT);
    pinMode(slots[i].greenLedPin, OUTPUT);
    pinMode(slots[i].redLedPin, OUTPUT);
    digitalWrite(slots[i].trigPin, LOW);
  }
}

// ==========================================
// MAIN LOOP
// ==========================================
void loop() {
  // 1. Read Distance Sensors
  for (uint8_t i = 0; i < NUM_SLOTS; i++) {
    slotDistances[i] = readUltrasonicDistance(slots[i].trigPin, slots[i].echoPin);
  }

  // 2. Evaluate Occupancy States
  processParkingLogic();

  // 3. Update Hardware Outputs
  updateLEDIndicators();
  updateDisplayOutput();
  updateAlertsAndActuators();

  // 4. Send Data for UI Dashboard over Serial
  sendDataToUI();

  delay(200);
}

// ==========================================
// HARDWARE LOGIC FUNCTIONS
// ==========================================
float readUltrasonicDistance(uint8_t trigPin, uint8_t echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    return 400.0; // Safe timeout fallback
  }

  return (duration * SOUND_SPEED) / 2.0;
}

void processParkingLogic() {
  uint8_t freeCount = 0;

  for (uint8_t i = 0; i < NUM_SLOTS; i++) {
    if (slotDistances[i] < DISTANCE_THRESHOLD) {
      slotOccupied[i] = true;
    } else {
      slotOccupied[i] = false;
      freeCount++;
    }
  }
  availableSlots = freeCount;
}

void updateLEDIndicators() {
  for (uint8_t i = 0; i < NUM_SLOTS; i++) {
    if (slotOccupied[i]) {
      digitalWrite(slots[i].greenLedPin, LOW);
      digitalWrite(slots[i].redLedPin, HIGH);
    } else {
      digitalWrite(slots[i].greenLedPin, HIGH);
      digitalWrite(slots[i].redLedPin, LOW);
    }
  }
}

void updateDisplayOutput() {
  lcd.setCursor(0, 0);
  for (uint8_t i = 0; i < NUM_SLOTS; i++) {
    lcd.print("S");
    lcd.print(i + 1);
    lcd.print(":");
    lcd.print(slotOccupied[i] ? "O " : "F ");
  }

  lcd.setCursor(0, 1);
  if (availableSlots == 0) {
    lcd.print("  PARKING FULL! ");
  } else {
    lcd.print("FREE SLOTS: ");
    lcd.print(availableSlots);
    lcd.print("   ");
  }
}

void updateAlertsAndActuators() {
  if (availableSlots == 0) {
    digitalWrite(BUZZER_PIN, HIGH);
    barrierGate.write(GATE_CLOSED_ANGLE);
  } else {
    digitalWrite(BUZZER_PIN, LOW);
    barrierGate.write(GATE_OPEN_ANGLE);
  }
}

void sendDataToUI() {
  // Outputs a comma-separated string like: DATA:1,0,1,0,2
  // Format: DATA:Slot1,Slot2,Slot3,Slot4,AvailableSlots
  Serial.print("DATA:");
  Serial.print(slotOccupied[0] ? "1" : "0"); Serial.print(",");
  Serial.print(slotOccupied[1] ? "1" : "0"); Serial.print(",");
  Serial.print(slotOccupied[2] ? "1" : "0"); Serial.print(",");
  Serial.print(slotOccupied[3] ? "1" : "0"); Serial.print(",");
  Serial.println(availableSlots);
}