// PIN DEFINITIONS for L293D INPUTS
const byte sigA_pin = A0;      // To L293D IN1
const byte sigA_inv_pin = A1;  // To L293D IN2
const byte sigB_pin = A2;      // To L293D IN3
const byte sigB_inv_pin = A3;  // To L293D IN4

// Potentiometers for control
const byte potPinFreq = A5; // Controls frequency (OCR1A)
const byte potPinPhase = A4; // Controls phase (OCR1B)

// Bitmasks for the four output pins
const byte sigA_mask = (1 << PC0);
const byte sigA_inv_mask = (1 << PC1);
const byte sigB_mask = (1 << PC2);
const byte sigB_inv_mask = (1 << PC3);

// Combined masks for toggling each transducer's pin pair
const byte transducer1_mask = sigA_mask | sigA_inv_mask;
const byte transducer2_mask = sigB_mask | sigB_inv_mask;

// Volatile variables to hold the timer register values
volatile uint16_t ocr1a_value = 199;
volatile uint16_t ocr1b_value = 0;

void setup() {
  // Start serial communication to display tuning values
  Serial.begin(9600);
  Serial.println("Combined Frequency and Phase Tuner Initialized.");

  // Set all four pins as outputs
  DDRC |= transducer1_mask | transducer2_mask;
  
  // Set the initial state of the pins so the pairs are inverted
  PORTC = sigA_inv_mask | sigB_inv_mask;

  // --- Initialize Timer1 ---
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;

  // Set Timer1 to CTC mode with no prescaler
  TCCR1B |= (1 << WGM12) | (1 << CS10);
  
  // Enable both compare match interrupts
  TIMSK1 |= (1 << OCIE1A) | (1 << OCIE1B);
  interrupts();
}

// ISR for Transducer 1 (Reference Signal)
// This toggles based on OCR1A, setting the frequency.
ISR(TIMER1_COMPA_vect) {
  PORTC ^= transducer1_mask;
}

// ISR for Transducer 2 (Phase-Shifted Signal)
// This toggles based on OCR1B, setting the phase.
ISR(TIMER1_COMPB_vect) {
  PORTC ^= transducer2_mask;
}

void loop() {
  // --- Read Potentiometers ---
  int potValueFreq = analogRead(potPinFreq);
  int potValuePhase = analogRead(potPinPhase);

  // --- Calculate Register Values ---
  // Map the frequency pot to our desired frequency range (e.g., 38kHz to 42kHz)
  ocr1a_value = map(potValueFreq, 0, 1023, 215, 185);

  // Map the phase pot to the full range of the current timer cycle (0 to ocr1a_value).
  // This ensures the phase shift is always scaled correctly, even as the frequency changes.
  ocr1b_value = map(potValuePhase, 0, 1023, 0, ocr1a_value);

  // --- Atomically Update Timer Registers ---
  noInterrupts();
  OCR1A = ocr1a_value;
  OCR1B = ocr1b_value;
  interrupts();

  // --- Calculate and Print Feedback ---
  float currentFreq = 16000000.0 / (2.0 * (ocr1a_value + 1.0));
  float phaseShift = (float)ocr1b_value / (float)ocr1a_value * 180;

  Serial.print("Freq: ");
  Serial.print(currentFreq / 1000.0, 2);
  Serial.print("kHz (OCR1A: ");
  Serial.print(ocr1a_value);
  Serial.print(")\t Phase: ");
  Serial.print(phaseShift, 1);
  Serial.print(" (OCR1B: ");
  Serial.print(ocr1b_value);
  Serial.println(")");
  
  delay(100); // Slow down serial output
}
