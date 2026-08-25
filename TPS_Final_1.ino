// Verified Analog MT6701 Staggered Mono-Motronic Interface
const int ANALOG_IN_PIN = A0; // Sensor analog output connected here
const int TRACK1_PIN = 9;     // Output to Plug Pin 2 (D9 PWM)
const int TRACK2_PIN = 10;    // Output to Plug Pin 3 (D10 PWM)

// Mechanical constraints expressed in Arduino analog units (0 to 1023)
// A 90-degree sweep is exactly 1/4 of a full 360-degree circle.
// (360 degrees = 1023 steps, so 90 degrees = ~256 steps)
const float TOTAL_SWEEP_STEPS = 256.0; 
const float TRACK1_LIMIT_STEPS = 68.0; // 24 degrees is roughly 68 steps

int initialPowerOnValue = -1;

void setup() {
  Serial.begin(115200); // High-speed monitor output
  pinMode(TRACK1_PIN, OUTPUT);
  pinMode(TRACK2_PIN, OUTPUT);
  Serial.println("Analog MT6701 Mono-Motronic Interface Active");
}

void loop() {
  // Read the live analog position directly from the encoder (0 to 1023)
  int currentSensorValue = analogRead(ANALOG_IN_PIN);
  
  // 1. Instantly lock whatever voltage the sensor has at boot as absolute mechanical zero
  if (initialPowerOnValue < 0) {
    initialPowerOnValue = currentSensorValue;
    Serial.print("Closed Throttle Base Voltage Captured at Step: "); 
    Serial.println(initialPowerOnValue);
  }

  // 2. Compute steps traveled from key-on position, using absolute value to eliminate direction
  int deltaSteps = abs(currentSensorValue - initialPowerOnValue);
  
  // Constrain the travel data to prevent out-of-bounds calculations
  float virtualSteps = constrain(deltaSteps, 0.0, TOTAL_SWEEP_STEPS);

  int pwmTrack1;
  int pwmTrack2;

  // --- STAGGERED DUAL-ZONE LOGIC (MONO-MOTRONIC) ---
  if (virtualSteps <= TRACK1_LIMIT_STEPS) {
    // ZONE 1: Initial opening up to 24°
    // Track 1 sweeps 0.16V to 4.8V while Track 2 stays locked at zero volts
    pwmTrack1 = mapFloat(virtualSteps, 0.0, TRACK1_LIMIT_STEPS, (0.16 / 5.0) * 255, (4.8 / 5.0) * 255);
    pwmTrack2 = 0; 
  } 
  else {
    // ZONE 2: 24° to 90° (Full Throttle)
    // Track 1 holds solid at 4.8V while Track 2 takes over and scales to 4.9V
    pwmTrack1 = (4.8 / 5.0) * 255; 
    pwmTrack2 = mapFloat(virtualSteps, TRACK1_LIMIT_STEPS, TOTAL_SWEEP_STEPS, 0.1, (4.9 / 5.0) * 255);
  }

  // Send the outputs to your low-pass RC filters to convert PWM back to steady DC Volts
  analogWrite(TRACK1_PIN, pwmTrack1);
  analogWrite(TRACK2_PIN, pwmTrack2);

  // Live stream telemetry to your PC screen
  Serial.print("Raw_In: ");    Serial.print(currentSensorValue);
  Serial.print(" | Travel: ");  Serial.print((virtualSteps / 1023.0) * 360.0, 1); Serial.print("°");
  Serial.print(" | Track1: ");  Serial.print((pwmTrack1 * 5.0) / 255.0, 2);       Serial.print("V");
  Serial.print(" | Track2: ");  Serial.print((pwmTrack2 * 5.0) / 255.0, 2);       Serial.println("V");

  delay(15); // Fast loop cycle for reliable engine tracking
}

// Float version of map function to preserve exact voltage fractions
float mapFloat(float x, float in_min, float in_max, float out_min, float out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
