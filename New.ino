#include <CheapStepper.h>
#include <Servo.h>

Servo servo1;

#define IR_PIN 5
#define PROXI_PIN 6
#define SERVO_PIN 3

CheapStepper stepper(8, 9, 10, 11);

// Define positions
const int SERVO_CLOSED = 140;
const int SERVO_OPEN = 0;
const int NON_METAL_BIN_ANGLE = 105;
const int METAL_BIN_ANGLE = 80;

// Variables for debouncing
unsigned long lastDetectionTime = 0;
const unsigned long DEBOUNCE_DELAY = 1000;
bool servoAttached = false;

void setup() {
  Serial.begin(9600);
  Serial.println("Waste Segregation System Initializing...");

  pinMode(PROXI_PIN, INPUT_PULLUP);
  pinMode(IR_PIN, INPUT);
  
  // Ensure servo pin starts low
  pinMode(SERVO_PIN, OUTPUT);
  digitalWrite(SERVO_PIN, LOW);

  stepper.setRpm(17);
  
  Serial.println("System Ready");
}

void loop() {
  // Read sensors
  int irValue = digitalRead(IR_PIN);
  int proxiValue = digitalRead(PROXI_PIN);
  
  // Print ensor values
  Serial.print("IR: ");
  Serial.print(irValue);
  Serial.print(" | Proxi: ");
  Serial.println(proxiValue);
  
  // Check if waste is detected with debouncing
  if (irValue == LOW) {
    unsigned long currentTime = millis();
    
    if (currentTime - lastDetectionTime > DEBOUNCE_DELAY) {
      lastDetectionTime = currentTime;
      Serial.println("Waste detected");
      
      delay(100);
      
      int confirmedProxi = digitalRead(PROXI_PIN);
      
      if (confirmedProxi == LOW) {
        handleMetalWaste();
      } else {
        handleNonMetalWaste();
      }
    }
  }
  
  delay(100);
}

void attachServo() {
  if (!servoAttached) {
    servo1.attach(SERVO_PIN);
    delay(100); // Initialize Servo
    servoAttached = true;
  }
}

void detachServo() {
  if (servoAttached) {
    // Move to closed position before detaching
    servo1.write(SERVO_CLOSED);
    delay(500);
    servo1.detach();
    digitalWrite(SERVO_PIN, LOW); // Ensure pin is low
    servoAttached = false;
  }
}

void handleMetalWaste() {
  Serial.println("Metal detected → Sending to Metal Bin");
  
  // Move to metal bin position
  stepper.moveDegreesCW(METAL_BIN_ANGLE);
  delay(500);
  
  // Operate flap
  operateFlap();
  
  // Return to default position
  stepper.moveDegreesCCW(METAL_BIN_ANGLE);
  delay(500);
  
  Serial.println("Metal waste processed successfully");
}

void handleNonMetalWaste() {
  Serial.println("Non-Metal detected → Sending to Non-Metal Bin");
  
  // Move to non-metal bin position
  stepper.moveDegreesCCW(NON_METAL_BIN_ANGLE);
  delay(500);
  
  // Operate flap
  operateFlap();
  
  // Return to default position
  stepper.moveDegreesCW(NON_METAL_BIN_ANGLE);
  delay(500);
  
  Serial.println("Non-metal waste processed successfully");
}

void operateFlap() {
  attachServo(); // Attach servo
  
  servo1.write(SERVO_OPEN);  // Open flap
  delay(1000);
  servo1.write(SERVO_CLOSED); // Close flap
  delay(500);
  
  detachServo(); // Detach servo to prevent twitching
}