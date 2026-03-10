/*
 * Car Parking System with Arduino
 * Features:
 * - IR Sensor 1: Detects car entry (increments counter)
 * - IR Sensor 2: Detects car exit (decrements counter)
 * - 16x2 LCD Display: Shows available parking slots
 * - Servo Motor: Controls barrier gate
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// Pin Definitions
#define IR_ENTRY 2        // IR Sensor 1 (Entry) - Digital Pin 2
#define IR_EXIT 4         // IR Sensor 2 (Exit) - Digital Pin 7
#define SERVO_PIN 3       // Servo Motor - Digital Pin 9

// Parking Configuration
#define TOTAL_SLOTS 5    // Total number of parking slots

// LCD Configuration (I2C Address: 0x27 or 0x3F)
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Change to 0x3F if 0x27 doesn't work

// Servo Motor
Servo gateServo;

// Variables
int availableSlots = TOTAL_SLOTS;

// Stable state detection variables
bool entryProcessed = false;
bool exitProcessed = false;
unsigned long entryDetectStartTime = 0;
unsigned long exitDetectStartTime = 0;
unsigned long stableDetectionTime = 100;  // Sensor must be LOW for 100ms continuously
unsigned long cooldownTime = 3000;  // 3 second cooldown after processing
unsigned long lastEntryProcessTime = 0;
unsigned long lastExitProcessTime = 0;

void setup() {
  // Initialize Serial Monitor
  Serial.begin(9600);
  
  // Initialize IR Sensors
  pinMode(IR_ENTRY, INPUT);
  pinMode(IR_EXIT, INPUT);
  
  // Initialize Servo Motor
  gateServo.attach(SERVO_PIN);
  gateServo.write(0);  // Gate closed position (0 degrees)
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  
  // Display Welcome Message
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("  PARKING LOT  ");
  lcd.setCursor(0, 1);
  lcd.print("   SYSTEM ON   ");
  delay(2000);
  
  // Display Initial Status
  updateDisplay();
  
  Serial.println("Parking System Initialized");
  Serial.print("Total Slots: ");
  Serial.println(TOTAL_SLOTS);
}

void loop() {
  // Read IR Sensor States (LOW = Object Detected, HIGH = No Object)
  int currentEntryState = digitalRead(IR_ENTRY);
  int currentExitState = digitalRead(IR_EXIT);
  
  // DEBUG: Print sensor states every 1 second
  static unsigned long lastPrintTime = 0;
  if (millis() - lastPrintTime > 1000) {
    Serial.print("Entry Sensor (Pin 2): ");
    Serial.print(currentEntryState == LOW ? "DETECTED" : "CLEAR");
    Serial.print(" [RAW: ");
    Serial.print(currentEntryState);
    Serial.print("] | Exit Sensor (Pin 4): ");
    Serial.print(currentExitState == LOW ? "DETECTED" : "CLEAR");
    Serial.print(" [RAW: ");
    Serial.print(currentExitState);
    Serial.println("]");
    
    // Show detection progress
    if (entryDetectStartTime > 0) {
      Serial.print("  -> Entry detecting for: ");
      Serial.print(millis() - entryDetectStartTime);
      Serial.println("ms");
    }
    if (exitDetectStartTime > 0) {
      Serial.print("  -> Exit detecting for: ");
      Serial.print(millis() - exitDetectStartTime);
      Serial.println("ms");
    }
    
    lastPrintTime = millis();
  }
  
  // ===== ENTRY SENSOR STABLE STATE DETECTION =====
  if (currentEntryState == LOW) {
    // Sensor is detecting something
    if (entryDetectStartTime == 0) {
      // First detection, start the timer
      entryDetectStartTime = millis();
    } else if (!entryProcessed && (millis() - entryDetectStartTime >= stableDetectionTime)) {
      // Sensor has been LOW continuously for the required time
      // Check cooldown period
      if (millis() - lastEntryProcessTime >= cooldownTime) {
        // Valid detection! Process it
        if (availableSlots > 0) {
          availableSlots--;
          Serial.println(">>> Car Entered (IN) <<<");
          Serial.print("Available Slots: ");
          Serial.println(availableSlots);
          
          openGate();
          delay(2000);
          closeGate();
          
          updateDisplay();
        } else {
          displayParkingFull();
        }
        
        entryProcessed = true;
        lastEntryProcessTime = millis();
      }
    }
  } else {
    // Sensor is clear, reset detection
    entryDetectStartTime = 0;
    entryProcessed = false;
  }
  
  // ===== EXIT SENSOR STABLE STATE DETECTION =====
  if (currentExitState == LOW) {
    // Sensor is detecting something
    if (exitDetectStartTime == 0) {
      // First detection, start the timer
      exitDetectStartTime = millis();
    } else if (!exitProcessed && (millis() - exitDetectStartTime >= stableDetectionTime)) {
      // Sensor has been LOW continuously for the required time
      // Check cooldown period
      if (millis() - lastExitProcessTime >= cooldownTime) {
        // Valid detection! Process it
        if (availableSlots < TOTAL_SLOTS) {
          availableSlots++;
          Serial.println("<<< Car Exited (OUT) >>>");
          Serial.print("Available Slots: ");
          Serial.println(availableSlots);
          
          openGate();
          delay(2000);
          closeGate();
          
          updateDisplay();
        }
        
        exitProcessed = true;
        lastExitProcessTime = millis();
      }
    }
  } else {
    // Sensor is clear, reset detection
    exitDetectStartTime = 0;
    exitProcessed = false;
  }
  
  delay(10);  // Small delay for stability (faster sensor checking)
}

// Function to update LCD display
void updateDisplay() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Total Slots: ");
  lcd.print(TOTAL_SLOTS);
  
  lcd.setCursor(0, 1);
  lcd.print("Available: ");
  lcd.print(availableSlots);
  
  // Show status indicator
  if (availableSlots == 0) {
    lcd.setCursor(15, 1);
    lcd.print("F");  // F = Full
  } else {
    lcd.setCursor(15, 1);
    lcd.print("*");  // * = Available
  }
}

// Function to display parking full message
void displayParkingFull() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("  PARKING FULL  ");
  lcd.setCursor(0, 1);
  lcd.print("  SORRY! NO SLOT");
  delay(2000);
  updateDisplay();
}

// Function to open gate (servo to 90 degrees)
void openGate() {
  Serial.println("Opening Gate...");
  gateServo.write(90);  // Move directly to 90 degrees (instant)
  delay(500);  // Wait 500ms for servo to reach position
  Serial.println("Gate Opened at 90 degrees");
}

// Function to close gate (servo to 0 degrees)
void closeGate() {
  Serial.println("Closing Gate...");
  gateServo.write(0);  // Move directly to 0 degrees (instant)
  delay(500);  // Wait 500ms for servo to reach position
  Serial.println("Gate Closed at 0 degrees");
}