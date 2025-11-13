#include <BPLib.h>
#include <SoftwareSerial.h>

SoftwareSerial bluetooth_con(14, 16); // RX and TX connections via pins 14 and 16 (see previous iterations for details)
BPLib *Bluetooth_Module; // Used to initialise Bluetooth

// INPUT COLUMN Definitions
const uint8_t NUM_COLS = 4;
#define col_1 18      // 18 MICRO, 11 LEO
#define col_2 19      // 19 MICRO, 10 LEO
#define col_3 20      // 20 MICRO,  9 LEO
#define col_4 21      // 21 MICRO,  8 LEO
// ARRAY of all rows
uint8_t arr_col[NUM_COLS] = {col_1, col_2, col_3, col_4};


// OUTPUT ROW Definitions
const uint8_t NUM_ROWS = 4;
#define row_1 6        // 6 MICRO,  2 LEO
#define row_2 7        // 7 MICRO,  3 LEO
#define row_3 8        // 8 MICRO,  4 LEO
#define row_4 9        // 9 MICRO,  5 LEO
// ARRAY of all columns
uint8_t arr_row[NUM_ROWS] = {row_1, row_2, row_3, row_4};

// STRUCT for Debouncing Bttons
/* 
  This stores details regarding:
  - Button ID
  - Button states
  - time of previous press
  - Debounce interval
*/
struct push_button {
  uint8_t ID_btn;
  bool state_btn;
  uint8_t time_prev_press;
  uint8_t time_debounce_interval_millis;
};

// Defining default debounce interval in milliseconds
uint8_t DEFAULT_DEBOUNCE_INTERVAL_MILLIS = 50;

// Array containing each button. The datatype of the array is the datatype of the STRUCTURE!
const uint8_t NUM_BTNS = NUM_COLS * NUM_ROWS;
push_button arr_btns[NUM_BTNS];

void setup() {
  // Serial port initialisation for debugging purposes (remove if needed)
  //Serial.begin(9600);

  // Software Serial connection for Bluetooth functionality
  bluetooth_con.begin(115200); 
  Bluetooth_Module = new BPLib(bluetooth_con);
  Bluetooth_Module->begin(BP_MODE_HID,BP_HID_KEYBOARD); // Initialise device as a KEYBOARD

  // Defining IO ports
  for (uint8_t idx_col = 0; idx_col < NUM_COLS; idx_col ++) {
    pinMode(arr_col[idx_col], INPUT);
  }
  for (uint8_t idx_row = 0; idx_row < NUM_ROWS; idx_row ++) {
    pinMode(arr_row[idx_row], OUTPUT);
    // Defaults each ROW to a passive state
    digitalWrite(arr_row[idx_row], HIGH);
  }

  // Defining button data structures
  for (uint8_t idx_btn = 0; idx_btn < NUM_BTNS; idx_btn ++) {
    // Stores 16 individual buttons into an array
    push_button arr_btns[idx_btn] = {idx_btn, 0, 0, DEFAULT_DEBOUNCE_INTERVAL_MILLIS};
  }
}

void loop() {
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
}

uint8_t get_button_ID(uint8_t row, uint8_t col) {
  // Returns the button ID: each button is labelled in ascending order
  return (NUM_COLS * col) + row;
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

void buttonAction(uint8_t ID) {
  /*
    Serial.print("Button ID Pressed: ");
    Serial.print(ID);
    Serial.print(".\n");  
  */
  switch (ID) {
    case 0:
      //bluetooth_con.print("0");
      Bluetooth_Module->sendString("0");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 1:
      Bluetooth_Module->sendString("1");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 2:
      Bluetooth_Module->sendString("2");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 3:
      Bluetooth_Module->sendString("3");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 4:
      Bluetooth_Module->sendString("4");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 5:
      Bluetooth_Module->sendString("5");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 6:
      Bluetooth_Module->sendString("6");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 7:
      Bluetooth_Module->sendString("7");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 8:
      Bluetooth_Module->sendString("8");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 9:
      Bluetooth_Module->sendString("9");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 10:
      Bluetooth_Module->sendString("10");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 11:
      Bluetooth_Module->sendString("11");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 12:
      Bluetooth_Module->sendString("12");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 13:
      Bluetooth_Module->sendString("13");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10);
      break;
    case 14:
      Bluetooth_Module->sendString("14");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10); 
      break;
    case 15:
      Bluetooth_Module->sendString("15");
      delay(10);
      Bluetooth_Module->keyboardReleaseAll();
      delay(10); 
      break;
    /*
    Case 0 - 15 correspond to each button press
    */
    default:
    // Case occurs if the ID is out of range
      break;    
  }
}