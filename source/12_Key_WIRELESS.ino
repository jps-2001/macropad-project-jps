#include <BPLib.h>
#include <SoftwareSerial.h>

SoftwareSerial bluetooth_con(14, 16); // RX and TX connections via pins 14 and 16 (see previous iterations for details)
BPLib *Bluetooth_Module; // Used to initialise Bluetooth - Uses Pointers (hence "->" instead of ".")

// INPUT COLUMN Definitions
const uint8_t NUM_COLS = 5;
#define col_0 15
#define col_1 18      // 18 MICRO, 11 LEO
#define col_2 19      // 19 MICRO, 10 LEO
#define col_3 20      // 20 MICRO,  9 LEO
#define col_4 21      // 21 MICRO,  8 LEO
// ARRAY of all rows
uint8_t arr_col[NUM_COLS] = {col_0, col_1, col_2, col_3, col_4};


// OUTPUT ROW Definitions
const uint8_t NUM_ROWS = 3;
#define row_1 8        // 6 MICRO,  2 LEO
#define row_2 6        // 7 MICRO,  3 LEO
#define row_3 7        // 8 MICRO,  4 LEO
// ARRAY of all columns
uint8_t arr_row[NUM_ROWS] = {row_1, row_2, row_3};

// STRUCT for Debouncing Buttons
/* 
  This stores details regarding:
  - Button states
  - time of previous press
  - Debounce interval
*/
struct push_button {
  bool state_btn;
  uint8_t time_prev_press;
  uint8_t time_debounce_interval_millis;
};

// Defining default debounce interval in milliseconds
uint8_t DEFAULT_DEBOUNCE_INTERVAL_MILLIS = 50;

// Array containing each button. The datatype of the array is the datatype of the STRUCTURE!
const uint8_t NUM_BTNS = NUM_COLS * NUM_ROWS;
push_button arr_btns[NUM_BTNS];


// const uint8_t NUM_ENCS = 2;
// Rotary Encoder Definitions
#define rotA0 2
#define rotA1 3
#define rotB0 5
#define rotB1 9

bool state_current_A0;
bool state_prev_A0 = 0;

bool state_current_A1;
bool state_prev_A1 = 0;

bool state_current_B0;
bool state_prev_B0 = 0;

bool state_current_B1;
bool state_prev_B1 = 0;

/*
// 2D array to store each pin of the encoder (not including switch)
uint8_t arr_pins[NUM_ENCS][2] = {{rotA0, rotA1}, {rotB0, rotB1}};

// STRUCT for rotary encoder details (used for scaling program)
struct encoder {
  uint8_t ID_pin0;
  uint8_t ID_pin1;
  bool state_prev_pin0;
};
encoder arr_encs[NUM_ENCS];
*/

// Battery Analysis and LED Pin Definitions
#define statusLED 10

void setup() {
  // Serial port initialisation for debugging purposes (remove if needed)
  //Serial.begin(9600);

  // Software Serial connection for Bluetooth functionality
  bluetooth_con.begin(115200); 
  Bluetooth_Module = new BPLib(bluetooth_con);

  // Defining IO ports
  for (uint8_t idx_col = 0; idx_col < NUM_COLS; idx_col ++) {
    pinMode(arr_col[idx_col], INPUT_PULLUP);
  }
  for (uint8_t idx_row = 0; idx_row < NUM_ROWS; idx_row ++) {
    pinMode(arr_row[idx_row], OUTPUT);
    // Defaults each ROW to a passive state
    digitalWrite(arr_row[idx_row], HIGH);
  }

  // Defining button data structures
  for (uint8_t idx_btn = 0; idx_btn < NUM_BTNS; idx_btn ++) {
    // Stores 16 individual buttons into an array
    push_button arr_btns[idx_btn] = {0, 0, DEFAULT_DEBOUNCE_INTERVAL_MILLIS};
  }

  pinMode(rotA0, INPUT);
  pinMode(rotA1, INPUT);
  pinMode(rotB0, INPUT);
  pinMode(rotB1, INPUT);

  /*
  // Defines individual encoders
  for (uint8_t idx_enc = 0; idx_enc < NUM_ENCS; idx_enc ++) {
    pinMode(arr_pins[idx_enc][0], INPUT_PULLUP);
    pinMode(arr_pins[idx_enc][1], INPUT_PULLUP);   
    // Creates scalable data structure for each encoder
    encoder arr_enc[idx_enc] = {arr_pins[idx_enc][0], arr_pins[idx_enc][1], digitalRead(arr_pins[0])};
  }
  */

  pinMode(statusLED, OUTPUT);
  digitalWrite(statusLED, LOW);
}

void loop() {
  label_start:
  // Set ROW states individually, allowing key press checks
  for (uint8_t idx_row = 0; idx_row < NUM_ROWS; idx_row ++) {

    // Activates ROW by setting LOW, allowing checks
    digitalWrite(arr_row[idx_row], LOW);
    // Reads COLUMN states individually, used to analyse buttons INDIVIDUALLY  
    for (uint8_t idx_col = 0; idx_col < NUM_COLS; idx_col ++) {

      // Retrieves the UNIQUE ID of the button
      uint8_t ID_btn = get_button_ID(idx_col, idx_row);
      // Checks for individual PRESSES of that button
      uint8_t state_btn_current = digitalRead(arr_col[idx_col]);
      // ID analysis Serial monitor
      /*
      Serial.print("ID ");
      Serial.print(ID_btn);
      Serial.print(" is being analysed.\n");
      */
      if (state_btn_current == 0) {
        // If a button return LOW, checks the debounce state of that button
        bool state_debounce = get_debounce_state(ID_btn);
        if (state_debounce) {
          // Button HAS been pressed -> undergo specific action
          set_debounce_state(ID_btn, 1);
          buttonAction(ID_btn);
        }

      }
      arr_btns[ID_btn].state_btn = state_btn_current;
    }
    // Resets ROW via setting HIGH
    digitalWrite(arr_row[idx_row], HIGH);

    // Buffer delay implemented between changing column states (could be unnecessary)
    delay(10);
  }

  /*
  // Single UNFINISHED analysis of LEFT Rotary Encoder. REQUIRES DEBOUNCING?
  state_current_A0 = digitalRead(rotA0);
  if (state_current_A0 != state_prev_A0) {
    state_current_A1 = digitalRead(rotA1);
    if (state_current_A1 != state_prev_A1) {
       if (state_current_A0 == 0 && state_current_A1 == 0) {
       clkRotationAction(0);
    }}
    else {
      if (state_current_A0 == 0 && state_current_A1 == 0) {
      antiClkRotationAction(0);
    }}
    state_prev_A0 = state_current_A0;
    state_prev_A1 = state_current_A1;
  }
  */

  // Currently VERY finicky
  state_current_A0 = digitalRead(rotA0);
  state_current_A1 = digitalRead(rotA1);

  if (state_current_A0 == state_prev_A0 && state_current_A1 == state_prev_A1) {
    // No change in position! - rotation hasn't occured
    goto label_start;
  }
  if (state_current_A0 ^ state_current_A1 == state_prev_A0 ^ state_prev_A1) {
    // Half a step change - this is undesired!
    goto label_start;
  }
  // State of pins must've changed!
  if (state_current_A0 ^ state_current_A1 == 1) {
    // One pin HIGH, one pin LOW
    if (state_current_A0 == state_prev_A0) {
      // Anti-clockwise movement!
      antiClkRotationAction(0);
    }
    else {
      // Clockwise movement!
      clkRotationAction(0);
    }
    
  }
  state_prev_A0 = state_current_A0;
  state_prev_A1 = state_current_A1;
  /*
  // Checking Rotary Encoder values
  for (uint8_t idx_enc = 0; idx_enc < NUM_ENCS; idx_enc ++) {
    bool state_current = digitalRead(arr_encs[idx_enc].ID_pin0);
    Serial.println(arr_pins[idx_enc][0]);
    Serial.println(arr_pins[idx_enc][1]);
    Serial.print("Encoder Number: ");
    Serial.println(idx_enc);
    Serial.print("Pin A: ");
    Serial.println(arr_encs[idx_enc].ID_pin0);
    Serial.print("Pin B: ");
    Serial.println(arr_encs[idx_enc].ID_pin1);


    Serial.print("Encoder Number: ");
    Serial.println(idx_enc);
    Serial.print("Current A: ");
    Serial.println(state_current);
    Serial.print("Previous A: ");
    Serial.println(arr_encs[idx_enc].state_prev_pin0);

    // NOTE: NOT currently using debounce. Could add to ENCODER structure and use existing debounce code!
    if (state_current != arr_encs[idx_enc].state_prev_pin0) {
      if (digitalRead(arr_encs[idx_enc].ID_pin1) != state_current) {
        // Clockwise rotation!
        clkRotationAction(idx_enc);
      }
      else {
        // Anti-clockwise rotation!
        antiClkRotationAction(idx_enc);
      }
    }

    // Updates encoder state
    arr_encs[idx_enc].state_prev_pin0 = state_current;
  }
    */
}

uint8_t scaledRead(uint8_t pin) {
  // Takes analogue reading of pin and scales ~40%
  // Returns a DIGITAL value
  uint8_t state_an = analogRead(pin); 
  uint8_t state_dig;
  if (state_an < 100) {
    state_dig = 0;
  }
  else {
    state_dig = 1;
  }
  return state_dig;
}

uint8_t get_button_ID(uint8_t col, uint8_t row) {
  // Returns the button ID: each button is labelled in ascending order
  return (NUM_COLS * row) + col;
}

void set_debounce_state(uint8_t ID, bool state) {
  arr_btns[ID].state_btn = state;
  if (state == 1) {
    // Updates the new press time if the button has been activated
    arr_btns[ID].time_prev_press = millis();
  }
}

bool get_debounce_state(uint8_t ID) {
  bool state_btn_prev = arr_btns[ID].state_btn;
  uint8_t time_prev_press = arr_btns[ID].time_prev_press;
  uint8_t time_debounce_interval_millis = arr_btns[ID].time_debounce_interval_millis;
  uint8_t time_current_press = millis();
  uint8_t time_since_prev_press = time_current_press - time_prev_press;

/*
  Serial.print("Retrieving Debounce State from Button: ");
  Serial.print(ID);
  Serial.print(".\n");
*/

  // Presses only occur if the previous state is HIGH and if sufficient time has passed since the last press
  // NOTE: checks for HIGH due to use of pull-up resistors: required stateis inverted (low means button pressed)
  bool state = 0;
  // Looking at LOW SWITCHING SIDE!
  if (state_btn_prev == 1 && time_since_prev_press > time_debounce_interval_millis) {
      state = 1;
  }
  else {
    state = 0;
  }
/*  
  Serial.print("Debounce State: ");
  Serial.print(state);
  Serial.print(".\n\n");
*/
  return state;
}

void sendConsumerReport(byte low_byte, byte high_byte) {
  // Sends Consumer Report - used for specific commands
  // Combination of High and Low bytes form a 16-bit word, corresponding to a command
  // To release the command key, low and high bytes must be '0x00'!
  bluetooth_con.write((byte)0xFD);
  bluetooth_con.write((byte)0x3);
  bluetooth_con.write((byte)0x3);
  bluetooth_con.write(low_byte);
  bluetooth_con.write(high_byte);  
}

void releaseConsumerReport() {
  // Sends a Consumer Report of word 0x00000000, to release whichever key is pressed
  sendConsumerReport((byte)0x00, (byte)0x00);
}

void buttonAction(uint8_t ID) { 
  switch (ID) {
    // Case 0 - 14 correspond to each button press - 10 doesn't exist!
    // Top Row Rotary Encoders: 0 and 5
    case 0:
      sendConsumerReport((byte)0x80, (byte)0x00);
      releaseConsumerReport();
      break;
    case 5:
      break;
  
    // Left Column: 1, 2, 3, 4
    case 1: // ASCII: 'c'
      Bluetooth_Module->keyboardPress((byte)0x6, BP_MOD_LEFT_CTRL);
      Bluetooth_Module->keyboardReleaseAll();
      break;
    case 2: // ASCII: 'z'
      Bluetooth_Module->keyboardPress((byte)0x1D, BP_MOD_LEFT_CTRL);
      Bluetooth_Module->keyboardReleaseAll();
      break;
    case 3: // ASCII 'f'
      Bluetooth_Module->keyboardPress((byte)0x9, BP_MOD_LEFT_CTRL);
      Bluetooth_Module->keyboardReleaseAll();    
      break;
    case 4: // ASCII: 'a'
      Bluetooth_Module->keyboardPress((byte)0x4, BP_MOD_LEFT_CTRL);
      Bluetooth_Module->keyboardReleaseAll();
      break;

    // Middle Column: 6, 7, 8, 9
    case 6: // ASCII: 'v'
      Bluetooth_Module->keyboardPress((byte)0x19, BP_MOD_LEFT_CTRL);
      Bluetooth_Module->keyboardReleaseAll();
      break;
    case 7: // ASCII: 'y'
      Bluetooth_Module->keyboardPress((byte)0x1C, BP_MOD_LEFT_CTRL);
      Bluetooth_Module->keyboardReleaseAll();
      break;
    case 8:
      break;
    case 9:
      break;

    // Right Column: 11, 12, 13, 14
    case 11: // ASCII: 's'
      Bluetooth_Module->keyboardPress((byte)0x16, BP_MOD_LEFT_CTRL);
      Bluetooth_Module->keyboardReleaseAll();
      break;
    case 12: // ASCII: 'n'
      Bluetooth_Module->keyboardPress((byte)0x11, BP_MOD_LEFT_CTRL);
      Bluetooth_Module->keyboardReleaseAll();
      break;
    case 13:
      break;
    case 14: // ASCII: backspace
      Bluetooth_Module->keyboardPress((byte)0x2A, BP_MOD_LEFT_CTRL);
      Bluetooth_Module->keyboardReleaseAll();
      break;

    default:
    // Case occurs if the ID is out of range
      break;    
  }
}

void clkRotationAction(uint8_t ID) {
  Serial.println("CLK!");
  switch(ID) {
    case 0:
      sendConsumerReport((byte)0x20, (byte)0x00);
      releaseConsumerReport();
      break;
    case 1:
      Bluetooth_Module->keyboardPress((byte)0x1D, BP_MOD_NOMOD);
      Bluetooth_Module->keyboardReleaseAll();
      break;
  }
}

void antiClkRotationAction(uint8_t ID) {
  Serial.println("antiCLK!");
  switch(ID) {
    case 0:
      sendConsumerReport((byte)0x10, (byte)0x00);
      releaseConsumerReport();
      break;
    case 1:
      Bluetooth_Module->keyboardPress((byte)0x1C, BP_MOD_NOMOD);
      Bluetooth_Module->keyboardReleaseAll();
      break;
  }
}