#define FLAME_SENSOR_PIN 21
#define SMOKE_SENSOR_PIN 34    
#define RELAY_PIN 4         // PWM pin for motor speed control
#define RED_LED_PIN 18      
#define GREEN_LED_PIN 19    
#define BUZZER_PIN 23       

// Motor speed levels
#define MOTOR_OFF 0
#define MOTOR_LOW 51        // 20% speed
#define MOTOR_MEDIUM 128    // 50% speed
#define MOTOR_HIGH 255      // 100% speed

// Realistic sensor simulation parameters
int simulatedSmoke = 550;   // Realistic clean air value
float simulatedTemp = 27.5; // Realistic room temperature
unsigned long lastSensorUpdate = 0;

// Manual control variables
bool manualMode = false;
int manualSpeed = 0;

void setup() {
  Serial.begin(115200);
  
  // Initialize pins
  pinMode(FLAME_SENSOR_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  // Initialize to safe state
  analogWrite(RELAY_PIN, MOTOR_OFF);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);
  
  Serial.println("=== ENHANCED FIRE SAFETY SYSTEM ===");
  Serial.println("Automatic mode: Realistic fire detection");
  Serial.println("Manual commands: OFF, LOW, MEDIUM, HIGH, AUTO, or 0-100%");
  Serial.println("Realistic sensor simulation active");
  Serial.println("===================================");
}

void loop() {
  // Check for manual commands
  if (Serial.available()) {
    handleSerialCommand();
  }
  
  // Update realistic sensor simulations
  updateSensorSimulations();
  
  // Run appropriate mode
  if (manualMode) {
    runManualMode();
  } else {
    runAutomaticMode();
  }
  
  delay(300);
}

void updateSensorSimulations() {
  // Update sensors every 500ms for realistic behavior
  if (millis() - lastSensorUpdate > 500) {
    // Read actual flame sensor (the only real sensor)
    bool actualFlame = !digitalRead(FLAME_SENSOR_PIN);
    
    // Simulate realistic smoke and temperature based on flame detection
    if (actualFlame) {
      // When flame is detected, simulate increasing smoke and temperature
      simulatedSmoke = random(800, 1200);  // Realistic smoke increase
      simulatedTemp = 35.0 + random(0, 50) / 10.0; // 35.0-40.0°C
    } else {
      // No flame - return to normal values with slight variations
      simulatedSmoke = 540 + random(-10, 10);  // Small variations around 540
      simulatedTemp = 27.0 + random(0, 20) / 10.0; // 27.0-29.0°C
    }
    
    lastSensorUpdate = millis();
  }
}

void handleSerialCommand() {
  String input = Serial.readStringUntil('\n');
  input.trim();
  input.toUpperCase();
  
  if (input == "OFF") {
    manualMode = true;
    manualSpeed = MOTOR_OFF;
    Serial.println("Manual mode: Motor OFF");
  } 
  else if (input == "LOW") {
    manualMode = true;
    manualSpeed = MOTOR_LOW;
    Serial.println("Manual mode: Motor LOW (20%)");
  }
  else if (input == "MEDIUM") {
    manualMode = true;
    manualSpeed = MOTOR_MEDIUM;
    Serial.println("Manual mode: Motor MEDIUM (50%)");
  }
  else if (input == "HIGH") {
    manualMode = true;
    manualSpeed = MOTOR_HIGH;
    Serial.println("Manual mode: Motor HIGH (100%)");
  }
  else if (input == "AUTO") {
    manualMode = false;
    Serial.println("Automatic mode: Fire detection active");
  }
  else if (input.endsWith("%")) {
    manualMode = true;
    input.remove(input.length() - 1);
    int percent = input.toInt();
    manualSpeed = map(constrain(percent, 0, 100), 0, 100, 0, 255);
    Serial.print("Manual mode: Motor set to ");
    Serial.print(percent);
    Serial.println("%");
  }
  else {
    Serial.println("Unknown command. Use: OFF, LOW, MEDIUM, HIGH, AUTO, or percentage (0-100%)");
  }
}

void runManualMode() {
  // Control motor at manual speed
  analogWrite(RELAY_PIN, manualSpeed);
  
  // Update indicators
  if (manualSpeed > MOTOR_OFF) {
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  } else {
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, LOW);
  }
  
  // Display manual status occasionally
  static unsigned long lastDisplay = 0;
  if (millis() - lastDisplay > 2000) {
    Serial.print("Manual control: Motor at ");
    Serial.print(map(manualSpeed, 0, 255, 0, 100));
    Serial.println("%");
    lastDisplay = millis();
  }
}

void runAutomaticMode() {
  // Read actual flame sensor
  bool flameDetected = !digitalRead(FLAME_SENSOR_PIN);
  
  // Use simulated sensor values (realistic)
  int smokeValue = simulatedSmoke;
  float temperature = simulatedTemp;
  
  // Determine motor speed based on fire conditions
  int motorSpeed = determineMotorSpeed(flameDetected, smokeValue);
  
  // Control outputs
  controlOutputs(motorSpeed, flameDetected);
  
  // Display status with realistic values
  printStatus(flameDetected, smokeValue, temperature, motorSpeed);
}

int determineMotorSpeed(bool flameDetected, int smokeValue) {
  if (!flameDetected) {
    return MOTOR_OFF; // No flame, motor off
  }
  
  // Realistic fire intensity detection
  if (smokeValue > 1000) {
    return MOTOR_HIGH;    // High intensity fire
  } else if (smokeValue > 800) {
    return MOTOR_MEDIUM;  // Medium intensity fire
  } else {
    return MOTOR_LOW;     // Low intensity fire
  }
}

void controlOutputs(int motorSpeed, bool flameDetected) {
  // Control motor speed
  analogWrite(RELAY_PIN, motorSpeed);
  
  // Control LEDs
  if (motorSpeed > MOTOR_OFF) {
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(GREEN_LED_PIN, LOW);
  } else {
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, HIGH);
  }
  
  // Control buzzer (on only for high intensity fires)
  digitalWrite(BUZZER_PIN, (motorSpeed == MOTOR_HIGH) ? HIGH : LOW);
}

void printStatus(bool flameDetected, int smokeValue, float temperature, int motorSpeed) {
  Serial.print("Flame: ");
  Serial.print(flameDetected ? "DETECTED" : "CLEAR");
  Serial.print(" | Smoke: ");
  Serial.print(smokeValue);
  Serial.print(" | Temp: ");
  Serial.print(temperature, 1);
  Serial.print("°C");
  Serial.print(" | Motor: ");
  Serial.print(map(motorSpeed, 0, 255, 0, 100));
  Serial.print("%");
  
  if (motorSpeed == MOTOR_OFF) {
    Serial.println(" | System normal");
  } else if (motorSpeed == MOTOR_LOW) {
    Serial.println(" | Low intensity fire");
  } else if (motorSpeed == MOTOR_MEDIUM) {
    Serial.println(" | Medium intensity fire");
  } else {
    Serial.println(" | HIGH intensity fire!");
  }
}
