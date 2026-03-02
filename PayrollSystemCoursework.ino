#include <Wire.h>
#include <Adafruit_RGBLCDShield.h>
#include <utility/Adafruit_MCP23017.h>
Adafruit_RGBLCDShield lcd = Adafruit_RGBLCDShield();

#define DEBUG 1
# if DEBUG
  #define debugPrintStart(x) Serial.print("DEBUG: "); Serial.print(x)
  #define debugPrint(x) Serial.print(x)
  #define debugPrintlnStart(x) Serial.print("DEBUG: "); Serial.println(x)
  #define debugPrintln(x) Serial.println(x)
# else
  #undef DEBUG
  #define debugPrintStart(x)
  #define debugPrint(x)
  #define debugPrintlnStart(x)
  #define debugPrintln(x)
#endif

enum PensionStatus {
  PEN,
  NPEN
};


struct Account {
  char id[7];
  uint8_t grade;
  char jobTitle[18];
  PensionStatus pensionStatus;
  float salary;
};



// Maximum of 10 accounts at a time
Account accounts[10]; 

unsigned long selectDownSince = 0;
unsigned long previousMillis = 0;
unsigned long scrollMillis = 0;

bool selectButtonDown = false;
bool sync = true;

uint8_t accountCount = 0;
long int prevID = -1;
uint8_t selectedAccountID = 0;



bool validID = false;

bool scroll = false;
uint8_t scrollPos = 0;
char jobDisplayText[8];

void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);

  lcd.begin(16, 2);
  // Generated with https://omerk.github.io/lcdchargen/
  byte upArrowChar[8] = { 0b00100, 0b01110, 0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00000 };
  byte downArrowChar[8] = { 0b00000, 0b00100, 0b00100, 0b00100, 0b00100, 0b11111, 0b01110, 0b00100 };
  lcd.createChar(0, upArrowChar);
  lcd.createChar(1, downArrowChar);
  lcd.setBacklight(0x7);
}

// Function to update the state of the navigation arrows on the display based on the position of the selected account
void updateArrows() {
  // If at the bottom, remove down arrow
  if (selectedAccountID == (accountCount - 1)) {
    lcd.setCursor(0, 1);
    lcd.print(" ");
  }
  // If at the top remove the up arrow
  if (selectedAccountID == 0) {
    lcd.setCursor(0, 0);
    lcd.print(" ");
  }
  // Display down arrow if not at bottom
  if (selectedAccountID < (accountCount - 1)) {
    lcd.setCursor(0, 1);
    lcd.write((uint8_t)1);
  }
}

void display(bool forceRefresh = false) {
  if (forceRefresh || prevID != selectedAccountID) {
    prevID = selectedAccountID;

    lcd.clear();

    // Display the custom up and down arrows
    lcd.setCursor(0, 0);
    lcd.write((uint8_t)0);
    lcd.setCursor(0, 1);
    lcd.write((uint8_t)1);

    // Display the job grade
    lcd.setCursor(1, 0);
    lcd.print(accounts[selectedAccountID].grade);

    // Display the pension status
    lcd.setCursor(3, 0);
    if (accounts[selectedAccountID].pensionStatus == PEN) {
      lcd.print(" PEN");
    } else if (accounts[selectedAccountID].pensionStatus == NPEN) {
      lcd.print("NPEN");
    }


    // Display the salary
    lcd.setCursor(8, 0);
    lcd.print(accounts[selectedAccountID].salary);

    // Display the payroll number
    lcd.setCursor(1, 1);
    lcd.print(accounts[selectedAccountID].id);

    // Display the job title
    lcd.setCursor(9, 1);
    lcd.print(accounts[selectedAccountID].jobTitle);

    // Clear any strange characters in between
    lcd.setCursor(8, 1);
    lcd.print(" ");

    updateArrows();
    // Set the backlight to green if the pension status is PEN
    
    if (accounts[selectedAccountID].pensionStatus == PEN){
      lcd.setBacklight(0x2); 
    }
    // Set the backlight to red if the pension status is NPEN
    else if (accounts[selectedAccountID].pensionStatus == NPEN){
      lcd.setBacklight(0x1);
    }
  }
}

int countDashes(const String input) {
  // Count the number of -s in a string
  int count = 0;
  int pos = input.indexOf("-");
  if (pos != -1) {
    while (pos != -1) {
      count++;
      pos = input.indexOf("-", pos + 1);
    }
    return count;
  }
  return 0;
}


void scrollJobTitle() {
  if (!scroll) {
    return;
  }

  unsigned long currentMillis = millis();
  if (currentMillis - scrollMillis > 1000) { // Time delay between scrolls
    scrollMillis = currentMillis;

    int jobTitleLength = strlen(accounts[selectedAccountID].jobTitle);
    // Stop the scroll from looping back to the start too soon
    for (int i = 0; i < 7; i++) {
      int charIndex = (scrollPos + i);
      
      if (charIndex >= jobTitleLength) {
        jobDisplayText[i] = ' ';
      } else {
        jobDisplayText[i] = accounts[selectedAccountID].jobTitle[charIndex];
      }
    }

    jobDisplayText[7] = '\0';

    debugPrintStart(strlen(jobDisplayText));
    debugPrint("   ");
    debugPrint(jobDisplayText);
    debugPrint("   ");
    debugPrintln(scrollPos);

    // Update the display
    lcd.setCursor(9, 1);
    lcd.print(jobDisplayText);

    scrollPos += 2;

    // Reset scroll position after full cycle (including added spaces)
    if (scrollPos >= jobTitleLength) {
      // Reset scrollPos to stop memory overflow
      scrollPos = 0;
    }
  }
}



void loop() {
  char inputID[8];
  char tempAccountID[7];
  validID = false;
  uint8_t buttons = lcd.readButtons();
  if (sync == true) {
    unsigned long currentMillis = millis();

    // Check if 2 seconds have passed
    if (currentMillis - previousMillis >= 2000) {
      previousMillis = currentMillis;  
      Serial.print('R');
    }
    // Set the backlight to yellow until command BEGIN is sent
    lcd.setBacklight(0x3);
    if (Serial.available() > 0) {
      String command = Serial.readString();
    
      if (command == "BEGIN") {
        sync = false;
        Serial.println("UDCHARS,SCROLL");
        debugPrintlnStart(command);
        lcd.setBacklight(0x7);
      }
    }
    return;
  }

  // Determine whether to scroll the job title
  if (accountCount > 0){
    if (strlen( accounts[selectedAccountID].jobTitle) > 7){
      if (!selectButtonDown){
        scroll = true;
        scrollJobTitle();
      }
      else{}

    }
    else{
      scroll = false;
    }
  }
  



  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    debugPrintlnStart(command);
    char thirdChar = command.substring(3).charAt(0);
    debugPrintlnStart(thirdChar);
    if ((int)thirdChar != 45) {
      Serial.println(F("ERROR: Command is not formatted correctly"));
      return;
    }
    if (command.substring(0, 3) == "ADD") {
      if (accountCount <= ((sizeof(accounts) / sizeof(accounts[0])-1))) {
        // Check there is not a - in the job title by going over every character
        String jobTitle = command.substring(14); 
        for (int i = 0; i < jobTitle.length(); i++) {
            if (jobTitle[i] == '-') {
                Serial.println(F("ERROR: '-' is not a valid character in job title"));
                return;
            }
        }
        if (countDashes(command) == 3) {
          char idEndChar;
          idEndChar = command.substring(11).charAt(0);
          // Check if a dash is in the correct position at after the ID
          if ((int)idEndChar != 45) {
            Serial.println(F("ERROR: ID is not formatted correctly"));
            return;
          }

          // Loop through every character in the ID to ensure there are only numbers
          bool idIsNumeric = true;
          for (int i = 0; i < command.substring(4,11).length(); i++){
            if (!isDigit(command.substring(4,11)[i])) {
               idIsNumeric = false; 
               break;
            }
          }
          if (idIsNumeric == false){
            Serial.println(F("ERROR: ID must be made up of numbers only"));
            return;
          }


          bool jobTitleIsValid = true;
          int jobTitleStartPos = command.lastIndexOf("-") + 1;
          if (command.substring(jobTitleStartPos).length() < 3 || command.substring(jobTitleStartPos).length() > 17){
            Serial.println(F("ERROR: Job title must be between 3 and 17 characters long"));
            return;
          }
          // Check through all chars in the job title for any invalid character
          for (int i = 0; i < command.substring(jobTitleStartPos).length(); i++) { 
            char c = command.substring(jobTitleStartPos).charAt(i); 
            if (!(isAlphaNumeric(c) || c == '_')) { 
              jobTitleIsValid = false; 
              break;
            }
          }
          if (jobTitleIsValid == false){
            Serial.println(F("ERROR: Job title contains invalid characters"));
            return;
          }
          



        // Check if the account already exists
        bool accountExists = false;
        char tempAccountID[7];
        command.substring(4, 12).toCharArray(inputID, 8);
        // Loop through every account and compare the IDs
        for (int i = 0; i < accountCount; i++) {
            strncpy(tempAccountID, accounts[i].id, 7);
            tempAccountID[7] = '\0';
            if (strcmp(tempAccountID, inputID) == 0) {
                accountExists = true;
                break;
            }
        }
        
        if (accountExists) {
            Serial.println(F("ERROR: Account with that ID already exists"));
            return; 
        }
        // If all checks pass, create the account
          command.substring(4, 12).toCharArray(accounts[accountCount].id, 8);
          accounts[accountCount].grade = command.substring(12, 13).toInt();
          command.substring(14).toCharArray(accounts[accountCount].jobTitle, 18);
          accounts[accountCount].pensionStatus = PEN;
          accounts[accountCount].salary = 00000.00;
          accountCount = accountCount + 1;
          updateArrows();
          debugPrintlnStart("Created account");
        } else {
          Serial.println(F("ERROR: Job Title or Job Grade not given"));
        }
      }
      else{
        Serial.println(F("ERROR: Maximum number of accounts created"));
      }
    }
    if (command.substring(0, 3) == "PST") {
      if (countDashes(command) == 2) {
        int lastDashIndex = command.lastIndexOf("-");
        command.substring(4, 12).toCharArray(inputID, 8);
        if (command.substring(12, 17) == "PEN") {
          // Loop through all accounts, and change the pension status if matching ID and pension status is NPEN
          for (int i = 0; i < (sizeof(accounts) / sizeof(accounts[0])); i++) {
            char tempAccountID[7];
            strncpy(tempAccountID, accounts[i].id, 7);
            tempAccountID[7] = '\0';

            debugPrintStart("InputID: ");
            debugPrintln(inputID);
            debugPrintStart("TempAccountID: ");
            debugPrintln(tempAccountID);

            if (strcmp(tempAccountID, inputID) == 0) {
              validID = true;
              if (accounts[i].salary == 0.00){
                Serial.println(F("ERROR: Trying to change pension status when salary is set to 0.00"));
                return;
              }
              if (accounts[i].pensionStatus == PEN) {
                Serial.println(F("ERROR: Pension status already set to PEN"));
              } else {
                accounts[i].pensionStatus = PEN;
                if (selectedAccountID == i) {
                  display(true);
                }
                debugPrintlnStart("Changed pension status");
              }
            }
          }
        }

        else if (command.substring(12, 17) == "NPEN") {
          // Loop through all accounts, and change the pension status if matching ID and pension status is PEN
          for (int i = 0; i < (sizeof(accounts) / sizeof(accounts[0])); i++) {
            char tempAccountID[7];
            strncpy(tempAccountID, accounts[i].id, 7);
            tempAccountID[7] = '\0';

            debugPrintStart("InputID: ");
            debugPrintln(inputID);
            debugPrintStart("TempAccountID: ");
            debugPrintln(tempAccountID);

            if (strcmp(tempAccountID, inputID) == 0) {
              validID = true;
              if (accounts[i].salary == 0.00){
                Serial.println(F("ERROR: Trying to change pension status when salary is set to 0.00"));
                return;
              }
              if (accounts[i].pensionStatus == NPEN) {
                Serial.println(F("ERROR: Pension status already set to NPEN"));
              } else {
                accounts[i].pensionStatus = NPEN;
                if (selectedAccountID == i) {
                  display(true);
                }
                debugPrintlnStart("Changed pension status");
              }
              validID = true;
            }
          }
        }

        if (command.substring(12, 17) != "NPEN" && command.substring(12, 17) != "PEN") {
          Serial.println(F("ERROR: Not a valid option for pension status"));
          return;
        }
        if (validID == false) {
          Serial.println(F("ERROR: Account number doesn't exist"));
          return;
        }
      } else {
        Serial.println("ERROR: Invalid Format");
      }
    }
    if (command.substring(0, 3) == "GRD") {
      if (countDashes(command) == 2) {
        command.substring(4, 12).toCharArray(inputID, 8);
        bool changeGrade = false;
        int newGrade = command.substring(12).toInt();
        // Check the grade is between 0 and 9
        if (newGrade <= 0 || newGrade >= 9) {
          Serial.println(F("ERROR: Grade must be between 0 - 9"));
          return;
        }
        // Loop through every account and check the ID exists
        for (int i = 0; i < (sizeof(accounts) / sizeof(accounts[0])); i++) {
          strncpy(tempAccountID, accounts[i].id, 7);
          tempAccountID[7] = '\0';
          // Check the ID exists
          debugPrintStart("InputID: ");
          debugPrintln(inputID);
          debugPrintStart("TempAccountID: ");
          debugPrintln(tempAccountID);

          if (strcmp(tempAccountID, inputID) == 0) {
            validID = true;
            changeGrade = true;
          }
          if (changeGrade == true) {
            if (accounts[i].grade < newGrade) {
              accounts[i].grade = newGrade;
              if (selectedAccountID == i) {
                display(true);
              }
            } else {
              Serial.println(F("ERROR: New grade is not greater than current grade"));
              return;
            }
            changeGrade = false;
          }
        }
        if (validID == false) {
          Serial.println(F("ERROR: Account number doesn't exist"));
        }
      } else {
        Serial.println("ERROR: Invalid Format");
      }
    }
    if (command.substring(0, 3) == "SAL") {
      // Check the command is a valid syntax
      if (countDashes(command) == 2) {
        uint8_t idStartPos;

        idStartPos = command.indexOf("-") + 1;
        char idEndChar;
        idEndChar = command.substring(idStartPos + 7).charAt(0);
        if ((int)idEndChar == 45) {
          command.substring(4, 12).toCharArray(inputID, 8);
          // Loop through each account and find the account with the matching ID
          for (int i = 0; i < (sizeof(accounts) / sizeof(accounts[0])); i++) {
            strncpy(tempAccountID, accounts[i].id, 7);
            tempAccountID[7] = '\0';

            // Check the ID exists in the accounts array
            debugPrintStart("InputID: ");
            debugPrintln(inputID);
            debugPrintStart("TempAccountID: ");
            debugPrintln(tempAccountID);

            if (strcmp(tempAccountID, inputID) == 0) {
              validID = true;
              int salaryStartingPos = command.lastIndexOf("-") + 1;
              float newSalary = command.substring(salaryStartingPos, command.length()).toFloat();
              if (newSalary > 0.00 && newSalary < 99999.99) {
                accounts[i].salary = newSalary;
                if (selectedAccountID == i) {
                  display(true);
                }
              } else {
                Serial.println(F("ERROR: Salary out of range."));
                return;
              }
            }
          }
        } else {
          Serial.println(F("ERROR: ID is not correct length"));
          return;
        }
        if (validID == false) {
          Serial.println(F("ERROR: Account number doesn't exist"));
          return;
        }
      } else {
        Serial.println("ERROR: Invalid Format");
      }
    }
    if (command.substring(0, 3) == "CJT") {
      // Check the job title doesnt have a - in
      String jobTitle = command.substring(14); 
      for (int i = 0; i < jobTitle.length(); i++) {
        if (jobTitle[i] == '-') {
            Serial.println(F("ERROR: '-' is not a valid character in job title"));
            return;
        }
      }
      if (countDashes(command) != 2){
       Serial.println("ERROR: Invalid Format");
       return;
      }

      bool jobTitleIsValid = true;
      int jobTitleStartPos = command.lastIndexOf("-") + 1;
      if (command.substring(jobTitleStartPos).length() < 3 || command.substring(jobTitleStartPos).length() > 17){
        Serial.println(F("ERROR: Job title must be between 3 and 17 characters long"));
        return;
      }
      // Check through all chars in the job title for any invalid character
      for (int i = 0; i < command.substring(jobTitleStartPos).length(); i++) { 
        char c = command.substring(jobTitleStartPos).charAt(i); 
        if (!(isAlphaNumeric(c) || c == '_')) { 
          jobTitleIsValid = false; 
          break;
        }
      }
      if (jobTitleIsValid == false){
        Serial.println(F("ERROR: Job title contains invalid characters"));
        return;
      }


      uint8_t idStartPos;

      
      idStartPos = command.indexOf("-") + 1;
      char idEndChar;
      idEndChar = command.substring(idStartPos + 7).charAt(0);

      if ((int)idEndChar == 45) {
        command.substring(idStartPos, idStartPos + 7).toCharArray(inputID, 8);
        // Loop through every account and find the one with the matching ID
        for (int i = 0; i < (sizeof(accounts) / sizeof(accounts[0])); i++) {
          strncpy(tempAccountID, accounts[i].id, 7);
          tempAccountID[7] = '\0';

          // Check if the ID matches the inputted ID
          debugPrintStart("InputID: ");
          debugPrintln(inputID);
          debugPrintStart("TempAccountID: ");
          debugPrintln(tempAccountID);

          if (strcmp(tempAccountID, inputID) == 0) {
            validID = true;
            int jobTitleStart = command.indexOf("-", idStartPos) + 1;
            char jobTitle[18];
            command.substring(jobTitleStart).toCharArray(jobTitle, 18);
            if (strlen(jobTitle) >= 3 && strlen(jobTitle) <= 17) {
              strncpy(accounts[i].jobTitle, jobTitle, 18);
              accounts[i].jobTitle[17] = '\0';
              debugPrintlnStart(accounts[i].jobTitle);
              if (selectedAccountID == i) {
                display(true);
              }
            } else {
              Serial.println(F("ERROR: Job title must be be between 3-17 chars long."));
            }
          }
        }
      } else {
        Serial.println(F("ERROR: ID is not correct length"));
      }
      if (validID == false) {
        Serial.println(F("ERROR: Account number doesn't exist"));
      }
    }
    if (command.substring(0, 3) == "DEL") {
      // Check the ID is the correct length
      uint8_t idStartPos;
      idStartPos = command.indexOf("-") + 1;
      char idEndChar;
      idEndChar = command.substring(idStartPos + 7).charAt(0);

      if (command.length() == 11) {
        command.substring(4, 12).toCharArray(inputID, 8);
        // Find the index of the target account with the correct ID
        for (int i = 0; i < (sizeof(accounts) / sizeof(accounts[0])); i++) {
          strncpy(tempAccountID, accounts[i].id, 7);
          tempAccountID[7] = '\0';

          // Check the account exists
          debugPrintStart("InputID: ");
          debugPrintln(inputID);
          debugPrintStart("TempAccountID: ");
          debugPrintln(tempAccountID);
          
          if (strcmp(tempAccountID, inputID) == 0) {
            validID = true;
            debugPrintlnStart("Can delete");

            // Shift the array left after the account to be deleted has been found
            for (int j = i; j < (sizeof(accounts) / sizeof(accounts[0])); j++) {
              accounts[j] = accounts[j + 1];
            }
            selectedAccountID -= 1;
            if (accountCount > 0) {
              accountCount -= 1;
            }
            display(true);
            if (accountCount == 0) {
              lcd.clear();
            }
            updateArrows();
          }
        }
      } else {
        Serial.println(F("ERROR: ID is not correct length"));
      }
      if (validID == false) {
        Serial.println(F("ERROR: Account number doesn't exist"));
      }
    }
  }


  if (buttons & BUTTON_SELECT) {
    debugPrintlnStart("Select Button Down");
    if (!selectButtonDown) {
      // When the select button is just pressed
      selectDownSince = millis();
      selectButtonDown = true;
    } else if (millis() - selectDownSince > 1000) {
      // If select button held for more than 1 second
      lcd.clear();
      lcd.setBacklight(0x5);  // Purple backlight
      lcd.print("F426162");   // Display student ID
    }
  } else {
    if (selectButtonDown) {
      // When the select button is released
      selectButtonDown = false;
      lcd.setBacklight(0x7);
      if (accountCount == 0) {
        lcd.clear();
      } else {
        display(true);
      }
    }

    if (accountCount >= 1) {
      if (accountCount == 1) {
        selectedAccountID = 0;
        // Hide all arrows if there is only 1 account
        display();
        lcd.setCursor(0, 0);
        lcd.print(" ");
        lcd.setCursor(0, 1);
        lcd.print(" ");
      } else {

        if (buttons & BUTTON_DOWN) {
          if (selectedAccountID != (accountCount - 1)) {
          // Increment the selected account id and update display if down button is pressed and such an account is available
            selectedAccountID++;
            display();
            updateArrows();
            scrollMillis = 0;
            scrollPos = 0;
          }
        }
        if (buttons & BUTTON_UP) {
          if (selectedAccountID > 0) {
            // Decrement the selected account id and update display if the up button is pressed and such an account is available
            selectedAccountID--;
            display();
            updateArrows();
            scrollMillis = 0;
            scrollPos = 0;
          }
        }
      }
    }
  }
}
