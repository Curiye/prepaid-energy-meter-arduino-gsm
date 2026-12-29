/*
 * Prepaid Energy Meter Using Arduino and GSM Module (SIM900)
 * Undergraduate Graduation Project — Jamhuriya University of Science & Technology (JUST)
 * Case Study: Blue Sky Energy Co.
 *
 * Description:
 * Measures AC current via an ACS712 sensor, estimates active power consumption,
 * deducts prepaid credit in real time, displays status on a 16x2 LCD, controls
 * power supply via a relay module, and supports remote SMS commands/alerts.
 */

#include <LiquidCrystal.h>
#include <SoftwareSerial.h>
#include <stdlib.h>

// --- Pin Configuration ---
const int LCD_RS = 12, LCD_EN = 11, LCD_D4 = 5, LCD_D5 = 4, LCD_D6 = 3, LCD_D7 = 2;
const int GSM_RX_PIN = 9;
const int GSM_TX_PIN = 10;
const int SENSOR_PIN = A0;
const int RELAY_PIN  = 8;  // Active-LOW relay: LOW = ON, HIGH = OFF

// --- Hardware & Tariff Constants ---
const int MV_PER_AMP = 100;             // 100 mV/A for ACS712 20A module (66 for 30A)
const float ADC_VREF = 5.0;             // 5V ADC reference voltage
const unsigned int POWER_FACTOR = 85;   // Default power factor (85%)
const float TARIFF_FACTOR = 0.5;        // Conversion factor from recharged credit to watt units
const float LOW_BALANCE_THRESHOLD = 2.0;

// Replace with the recipient's mobile number in international format before uploading
const char* RECIPIENT_NUMBER = "+252XXXXXXXXX";

// --- Module Instances ---
LiquidCrystal lcd(LCD_RS, LCD_EN, LCD_D4, LCD_D5, LCD_D6, LCD_D7);
SoftwareSerial SIM900(GSM_RX_PIN, GSM_TX_PIN);

// --- Runtime State Variables ---
double voltageVPP = 0.0;
double voltageRMS = 0.0;
double ampsRMS    = 0.0;
float powerWatts  = 0.0;
float balanceWatts = 0.0;

bool isPowerCutOff       = false;
bool lowBalanceNotified  = false;
bool insufficientNotified = false;

// --- Function Prototypes ---
float measureVPP();
void deductBalance();
void processIncomingSMS();
void updateLCD();
void sendSMS(const String& messageText);
void sendBalanceSMS();

void setup() {
  Serial.begin(19200);
  SIM900.begin(19200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);  // Start with relay OFF until credit is available

  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Prepaid Meter");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  // Wait for SIM900 GSM module to connect to the cellular network
  delay(2000);

  // Configure SIM900 to SMS text mode and route incoming SMS to serial output
  SIM900.print("AT+CMGF=1\r");
  delay(100);
  SIM900.print("AT+CNMI=2,2,0,0,0\r");
  delay(100);

  lcd.clear();
  lcd.print("System Running");
}

void loop() {
  // 1. Measure current and estimate power
  voltageVPP = measureVPP();
  voltageRMS = (voltageVPP / 2.0) * 0.707;  // RMS conversion (1 / sqrt(2) ≈ 0.707)
  ampsRMS    = (voltageRMS * 1000.0) / MV_PER_AMP;
  powerWatts = (voltageRMS * ampsRMS) * (POWER_FACTOR / 100.0);

  // 2. Log readings to Serial Monitor
  Serial.print("Electric Current: ");
  Serial.print(ampsRMS, 3);
  Serial.println(" A");
  Serial.print("Power: ");
  Serial.print(powerWatts, 3);
  Serial.println(" W");
  Serial.print("Remaining Balance: ");
  Serial.print(balanceWatts, 3);
  Serial.println(" W");

  // 3. Handle incoming SMS commands and deduct active usage
  processIncomingSMS();
  deductBalance();

  // 4. Refresh 16x2 LCD display
  updateLCD();
}

// Samples the ACS712 analog output over 1 second to compute Peak-to-Peak voltage
float measureVPP() {
  int maxValue = 0;
  int minValue = 1024;
  uint32_t startTime = millis();

  while ((millis() - startTime) < 1000) {
    int readValue = analogRead(SENSOR_PIN);
    if (readValue > maxValue) maxValue = readValue;
    if (readValue < minValue) minValue = readValue;
  }

  return ((maxValue - minValue) * ADC_VREF) / 1024.0;
}

// Deducts power usage from prepaid balance and triggers alerts or relay cutoff
void deductBalance() {
  if (!isPowerCutOff) {
    balanceWatts -= powerWatts;
  }

  if (balanceWatts < LOW_BALANCE_THRESHOLD && balanceWatts >= 0.0) {
    if (!lowBalanceNotified) {
      Serial.println("Alert: Low Balance");
      sendSMS("Alert: Your electricity balance is low. Please recharge soon.");
      lowBalanceNotified = true;
    }
  }

  if (balanceWatts <= 0.0) {
    balanceWatts = 0.0;
    digitalWrite(RELAY_PIN, HIGH);  // Turn relay OFF (disconnect power)
    isPowerCutOff = true;

    if (!insufficientNotified) {
      Serial.println("Alert: Insufficient Balance — Power Disconnected");
      sendSMS("Your balance is insufficient. Power has been disconnected. Please recharge.");
      insufficientNotified = true;
    }
  }
}

// Parses incoming GSM SMS messages for recharge amounts or control codes
void processIncomingSMS() {
  if (SIM900.available() <= 0) {
    return;
  }

  String rawMessage = SIM900.readString();
  // Extract SMS body after standard SIM900 +CMT header when present
  String command = (rawMessage.length() > 51) ? rawMessage.substring(51) : rawMessage;
  command.trim();

  if (command.equals("*111#") || command.equalsIgnoreCase("ON")) {
    sendBalanceSMS();
  } else if (command.equals("*112#")) {
    digitalWrite(RELAY_PIN, LOW);   // Remote relay ON
    isPowerCutOff = false;
    Serial.println("Command: Power switched ON remotely.");
  } else if (command.equals("*113#")) {
    digitalWrite(RELAY_PIN, HIGH);  // Remote relay OFF
    isPowerCutOff = true;
    Serial.println("Command: Power switched OFF remotely.");
  } else {
    float rechargeAmount = command.toFloat();
    if (rechargeAmount > 0.0) {
      balanceWatts += rechargeAmount * TARIFF_FACTOR;
      isPowerCutOff = false;
      lowBalanceNotified = false;
      insufficientNotified = false;
      digitalWrite(RELAY_PIN, LOW);  // Restore power
      Serial.print("Recharged successfully. New Balance: ");
      Serial.println(balanceWatts, 2);
    } else {
      Serial.println("Unrecognized SMS command. Send a recharge value or *111# / *112# / *113#.");
    }
  }
}

// Updates both rows of the 16x2 LCD cleanly without erasing status warnings
void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Bal: ");
  lcd.print(balanceWatts, 1);
  lcd.print(" W");

  lcd.setCursor(0, 1);
  if (isPowerCutOff) {
    lcd.print("Please Recharge");
  } else if (balanceWatts < LOW_BALANCE_THRESHOLD) {
    lcd.print("Low Balance!");
  } else {
    lcd.print("Load: ");
    lcd.print(powerWatts, 1);
    lcd.print(" W");
  }
}

// Sends a formatted SMS notification via SIM900 AT commands
void sendSMS(const String& messageText) {
  SIM900.print("AT+CMGF=1\r");
  delay(1000);

  SIM900.print("AT+CMGS=\"");
  SIM900.print(RECIPIENT_NUMBER);
  SIM900.println("\"");
  delay(200);

  SIM900.println(messageText);
  delay(500);

  SIM900.write(26);  // ASCII Ctrl+Z to transmit SMS
  delay(3000);
}

void sendBalanceSMS() {
  String msg = "Your current balance is: " + String(balanceWatts, 2) + " W";
  sendSMS(msg);
}