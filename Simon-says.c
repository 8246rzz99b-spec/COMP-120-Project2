// COMP 120 Project 2 - Simon Says on an Arduino Uno
// A move is stored as one byte: 0 means left and 1 means right.
// The same index selects a matching LED and button from the two arrays.
const byte LED_PINS[] = {8, 9};       // Index 0 is left, index 1 is right.
const byte BUTTON_PINS[] = {2, 3};    // A pressed button connects the pin to GND.
const byte PIEZO_PIN = 10;
// All times below are in milliseconds. Each flash lasts a quarter second.
// GAP_MS separates flashes, RESPONSE_MS limits each answer, and
// DEBOUNCE_MS filters tiny electrical changes as a button settles.
const unsigned int LIGHT_MS = 250;
const unsigned int GAP_MS = 150;
const unsigned long RESPONSE_MS = 3000;
const unsigned int DEBOUNCE_MS = 20;
// Only 32 moves need to fit in memory at once, even on longer levels.
const byte BLOCK_SIZE = 32;
// Negative values distinguish no press and a double press from sides 0 and 1.
const int NO_BUTTON = -1;
const int BOTH_BUTTONS = -2;

// Play one note. Frequency in hertz sets the pitch; duration sets its length.
void playNote(unsigned int frequency, unsigned int duration) {
  tone(PIEZO_PIN, frequency);
  delay(duration);
  // Stop the sound, then leave a short silence so consecutive notes sound distinct.
  noTone(PIEZO_PIN);
  delay(35);
}

// Three notes rising in pitch tell the player that a new game is starting.
void playIntro() {
  playNote(330, 100);
  playNote(440, 100);
  playNote(660, 190);
}

// Use the side as an array index. HIGH lights that LED until the delay ends.
void flashLight(byte side) {
  digitalWrite(LED_PINS[side], HIGH);
  delay(LIGHT_MS);
  digitalWrite(LED_PINS[side], LOW);
  delay(GAP_MS);   // Two flashes on the same side must look like two moves.
}

// Read both buttons once. The internal pull-ups keep released pins HIGH.
// Pressing a button connects its pin to ground, so LOW means pressed.
int buttonState() {
  bool left = digitalRead(BUTTON_PINS[0]) == LOW;
  bool right = digitalRead(BUTTON_PINS[1]) == LOW;
  // Check both first. Otherwise a double press could be counted as left.
  if (left && right) return BOTH_BUTTONS;
  if (left) return 0;
  if (right) return 1;
  return NO_BUTTON;
}

// Wait for one answer. The & makes needsRelease a reference: changing it
// also changes the caller's flag, so a held button cannot count twice.
int waitForPress(bool &needsRelease) {
  // Track two times: when this move began and when the input last changed.
  unsigned long start = millis();
  unsigned long changedAt = start;
  int candidate = buttonState();
  // Elapsed time = current clock minus start. The deadline keeps running
  // even if the player holds a button or the contacts bounce.
  while (millis() - start < RESPONSE_MS) {
    int reading = buttonState();
    unsigned long now = millis();
    // A change starts a fresh stability check for this candidate reading.
    if (reading != candidate) {
      candidate = reading;
      changedAt = now;
    }
    // Accept a reading only after it stays the same for at least 20 ms.
    if (now - changedAt >= DEBOUNCE_MS) {
      if (candidate == NO_BUTTON) {
        // Both buttons are up. The next stable press can count.
        needsRelease = false;
      } else if (!needsRelease) {
        // Count this press once. Require a release before accepting another.
        needsRelease = true;
        return candidate;
      }
    }
  }
  // The three-second window expired before a new press was accepted.
  return NO_BUTTON;
}

// Reusing the game's seed reproduces the same prefix on every pass.
// Store 32 moves at a time so a long game cannot overrun the Uno's RAM.
// Write directly into the array supplied by the caller.
void fillSequence(byte sequence[], byte count) {
  for (byte i = 0; i < count; i++) {
    // random(2) returns 0 or 1. For example, [0, 0, 1] means left, left, right.
    sequence[i] = random(2);
  }
}

// Use the smaller of remaining and 32. Level 35 needs blocks of 32 and 3.
byte blockLength(unsigned long remaining) {
  if (remaining < BLOCK_SIZE) return (byte)remaining;
  return BLOCK_SIZE;
}

// Show the player the sequence. level is a local copy, so subtracting
// played moves here cannot change the round number in playGame.
void displaySequence(unsigned long seed, unsigned long level) {
  byte sequence[BLOCK_SIZE];
  // Rewind the random generator to this game's starting point. Level 2
  // therefore begins with the same first move the player saw on level 1.
  randomSeed(seed);
  // F() keeps fixed text in flash memory, saving the Uno's limited RAM.
  Serial.print(F("LED sequence: "));
  while (level > 0) {
    byte count = blockLength(level);
    fillSequence(sequence, count);
    for (byte i = 0; i < count; i++) {
      // The ? expression chooses L for 0 or R for 1 in the Serial Monitor.
      // flashLight shows the same move on the actual game display.
      Serial.print(sequence[i] == 0 ? 'L' : 'R');
      flashLight(sequence[i]);
    }
    // Remove the moves just displayed. Continue if more moves remain.
    level -= count;
  }
  Serial.println();
}

// Return true only if the player repeats every move correctly.
bool checkSequence(unsigned long seed, unsigned long level) {
  byte sequence[BLOCK_SIZE];
  // Replay the same random values used for display so we can check each move.
  randomSeed(seed);
  // Ignore a button the player is already holding when playback finishes.
  bool needsRelease = buttonState() != NO_BUTTON;
  Serial.print(F("You pressed: "));
  while (level > 0) {
    byte count = blockLength(level);
    fillSequence(sequence, count);
    for (byte i = 0; i < count; i++) {
      // Each call starts a new three-second timer for this one expected move.
      int pressed = waitForPress(needsRelease);
      // On timeout, tell playGame to end the round by returning false.
      if (pressed == NO_BUTTON) {
        Serial.println(F(" [time expired]"));
        return false;
      }
      // Print the actual input. A double press has its own label.
      if (pressed == BOTH_BUTTONS) Serial.print(F("[both]"));
      else Serial.print(pressed == 0 ? 'L' : 'R');
      // Compare with the move at this exact position. A mismatch plays a low
      // error note and ends the check immediately.
      if (pressed != sequence[i]) {
        Serial.println(F(" - Wrong!"));
        playNote(160, 240);
        return false;
      }
    }
    // This whole block matched. Check the next block if the level needs one.
    level -= count;
  }
  Serial.println();
  return true;
}

// Run one complete game using one seed, from the intro to game over.
void playGame(unsigned long seed) {
  Serial.println(F("Game starting..."));
  playIntro();
  // Start with one move. The empty middle clause means keep playing until
  // the return below. After a successful round, level++ adds one move.
  for (unsigned long level = 1; ; level++) {
    // Give the player a moment to get ready before the LEDs start flashing.
    delay(600);
    Serial.print(F("Level "));
    Serial.println(level);
    displaySequence(seed, level);
    // The ! means false: a mistake or timeout triggers the ending tune.
    if (!checkSequence(seed, level)) {
      Serial.println(F("Game over. Press RESET to play again."));
      playNote(392, 140);
      playNote(294, 140);
      playNote(196, 300);
      // Leave playGame after the descending tune. No new round starts.
      return;
    }
    // Reaching here means every move matched. Play the two-note success sound.
    Serial.println(F("Correct! Next level."));
    playNote(523, 100);
    playNote(784, 160);
  }
}

// Arduino calls setup once when the Uno powers on or resets.
void setup() {
  // Start the optional debugging output at 9600 baud.
  Serial.begin(9600);
  // Configure both sides. Outputs drive LEDs; input pull-ups read buttons.
  for (byte i = 0; i < 2; i++) {
    pinMode(LED_PINS[i], OUTPUT);
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);
  }
  pinMode(PIEZO_PIN, OUTPUT);
  // Leave A0 unconnected. Use a nonzero seed for Arduino randomSeed().
  // Combine the analog reading with the start-up time to vary the game.
  // 1UL is the unsigned long value 1.
  playGame(1UL + analogRead(A0) + micros());
}

// Arduino repeatedly calls loop after setup returns. Leaving it empty
// keeps the finished game quiet until reset.
void loop() {
  // Game over stays quiet until the player presses the Uno's RESET button.
}
