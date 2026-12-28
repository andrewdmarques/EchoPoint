// ============================================================
// EchoTouch - ESP8266 / NodeMCU
// Improved first-button-press reliability
// ============================================================


// Button input pins (original wiring)
const int button1Pin = 4;
const int button2Pin = 5;
const int button3Pin = 13;
const int button4Pin = 12;

// Audio output pins (original wiring)
const int audioPin1 = 14;
const int audioPin2 = 0;
const int audioPin3 = 16;
const int audioPin4 = 10;

// Power-hold signal pin
const int signalPin = 15;


// ============================================================
// Adjustable timing settings
// All values are in milliseconds
// ============================================================

// Allow the audio board to fully boot
const unsigned long startupHighTime = 1000;

// Duration of the initial audio trigger
const unsigned long startupPulseLength = 150;

// Power down after 120 seconds of inactivity
const unsigned long inactivityTime = 120000;

// Button polling interval
const unsigned long pollingInterval = 5;


// ============================================================
// Pin arrays
// ============================================================

const int buttonPins[] = {
  button1Pin,
  button2Pin,
  button3Pin,
  button4Pin
};

const int audioPins[] = {
  audioPin1,
  audioPin2,
  audioPin3,
  audioPin4
};


// ============================================================
// Variables
// ============================================================

unsigned long startupTime = 0;
unsigned long lastButtonPressTime = 0;

bool startupFinished = false;

// -1 means no startup button has been detected
int startupButton = -1;

// Prevent the startup button from triggering twice
bool waitForRelease[4] = {
  false, false, false, false
};


// ============================================================
// Remember the first button pressed during startup
// ============================================================

void detectStartupButton() {

  if (startupButton != -1) {
    return;
  }

  for (int i = 0; i < 4; i++) {

    if (digitalRead(buttonPins[i]) == HIGH) {

      startupButton = i;
      lastButtonPressTime = millis();

      break;
    }
  }
}


// ============================================================
// Setup
// ============================================================

void setup() {

  // Immediately keep the device powered on
  pinMode(signalPin, OUTPUT);
  digitalWrite(signalPin, HIGH);

  // Initialize button inputs
  for (int i = 0; i < 4; i++) {
    pinMode(buttonPins[i], INPUT);
  }

  // Capture the initial button as early as possible
  detectStartupButton();

  // Initialize audio outputs in their inactive HIGH state
  for (int i = 0; i < 4; i++) {

    digitalWrite(audioPins[i], HIGH);
    pinMode(audioPins[i], OUTPUT);
    digitalWrite(audioPins[i], HIGH);
  }

  // Initialize timers
  startupTime = millis();
  lastButtonPressTime = startupTime;

  // Start serial communication
  Serial.begin(9600);

  Serial.println();
  Serial.println("EchoTouch starting...");
}


// ============================================================
// Main loop
// ============================================================

void loop() {

  // ==========================================================
  // STARTUP MODE
  // ==========================================================

  if (!startupFinished) {

    // Continuously look for the initial button press
    detectStartupButton();

    // Keep all audio outputs inactive during startup
    for (int i = 0; i < 4; i++) {
      digitalWrite(audioPins[i], HIGH);
    }

    // Wait for the audio board to finish booting
    if (millis() - startupTime < startupHighTime) {

      // Allow ESP8266 background processing
      delay(1);

      return;
    }

    // Audio board should now be ready
    Serial.println("Audio board startup complete.");

    // Trigger the remembered button
    if (startupButton != -1) {

      Serial.print("Triggering startup button: ");
      Serial.println(startupButton + 1);

      // Send a LOW trigger to the selected audio channel
      digitalWrite(audioPins[startupButton], LOW);

      delay(startupPulseLength);

      // Return the audio output to HIGH
      digitalWrite(audioPins[startupButton], HIGH);

      // Prevent duplicate playback if button is still held
      waitForRelease[startupButton] =
        digitalRead(buttonPins[startupButton]) == HIGH;

      lastButtonPressTime = millis();

    } else {

      Serial.println("WARNING: No startup button detected.");
    }

    // Startup sequence is complete
    startupFinished = true;

    Serial.println("Entering normal operation.");

    return;
  }


  // ==========================================================
  // NORMAL BUTTON OPERATION
  // ==========================================================

  for (int i = 0; i < 4; i++) {

    bool buttonPressed =
      digitalRead(buttonPins[i]) == HIGH;

    // Prevent the startup button from triggering twice
    if (waitForRelease[i]) {

      digitalWrite(audioPins[i], HIGH);

      if (!buttonPressed) {

        waitForRelease[i] = false;

      } else {

        lastButtonPressTime = millis();
      }

      continue;
    }

    // Normal audio triggering
    if (buttonPressed) {

      digitalWrite(audioPins[i], LOW);

      lastButtonPressTime = millis();

    } else {

      digitalWrite(audioPins[i], HIGH);
    }
  }


  // ==========================================================
  // INACTIVITY SHUTDOWN
  // ==========================================================

  if (millis() - lastButtonPressTime >= inactivityTime) {

    digitalWrite(signalPin, LOW);

  } else {

    digitalWrite(signalPin, HIGH);
  }

  // Short polling delay
  delay(pollingInterval);
}
