#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

// ================= WIFI =================
const char* ssid = "password";
const char* password = "********";

// ================= TELEGRAM =================
#define BOT_TOKEN "token telegram"
#define CHAT_ID "id-boot"

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

// ================= LCD =================
LiquidCrystal_I2C lcd(0x27, 16, 2); 

// ================= LAMPE =================
const int lampPin = 23;

// ================= KEYPAD =================
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[ROWS] = {4, 5, 18, 19};
byte colPins[COLS] = {13, 14, 27, 26};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ================= PASSWORD =================
String currentPassword = "";
String enteredPassword = "";

// ================= TIMER NOUVEAU CODE =================
unsigned long previousPasswordMillis = 0;
const unsigned long passwordInterval = 60000; // 1 minute = 60000 ms

// ================= GESTION ERREURS =================
int wrongAttempts = 0;

// ================= BLOCAGE =================
bool locked = false;
unsigned long lockStartMillis = 0;
const unsigned long lockDuration = 30000; // 30 secondes

bool attemptMessageSent = false;

const int buzzerPin = 25;

void setup() {
  Serial.begin(115200);

  pinMode(lampPin, OUTPUT);
  digitalWrite(lampPin, LOW);

  lcd.init();
  lcd.backlight();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  client.setInsecure();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connected");
  delay(1000);

  randomSeed(micros());

  generateAndSendNewPassword();

  showEnterPassword();
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);
}

void loop() {
  // 1) Si le systeme est bloque, on affiche le temps restant
  if (locked) {
    handleLockMode();
    return;
  }

  // 2) Toutes les X minutes, generer un nouveau mot de passe
  unsigned long currentMillis = millis();
  if (currentMillis - previousPasswordMillis >= passwordInterval) {
    previousPasswordMillis = currentMillis;
    generateAndSendNewPassword();
    enteredPassword = "";
    showEnterPassword();
  }

  // 3) Lecture keypad
  char key = keypad.getKey();

  if (key) {
    Serial.print("Key pressed: ");
    Serial.println(key);
    

    if (key == '*') {
      enteredPassword = "";
      attemptMessageSent = false;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Cleared");
      delay(700);
      showEnterPassword();
    }
    else if (key == '#') {
      checkPassword();
    }
    else {
      if (enteredPassword.length() < 16) {
        enteredPassword += key;

        lcd.setCursor(0, 1);
        lcd.print("                "); // effacer la ligne 2
        lcd.setCursor(0, 1);

        for (int i = 0; i < enteredPassword.length(); i++) {
          lcd.print("*");
        }
      }
    }
  }
}

void generateAndSendNewPassword() {
  currentPassword = "";
  
  for (int i = 0; i < 4; i++) {
    currentPassword += String(random(0, 10));
  }

  Serial.print("New Password: ");
  Serial.println(currentPassword);

  bot.sendMessage(CHAT_ID, "Nouveau mot de passe : " + currentPassword, "");

 // lcd.clear();
  //lcd.setCursor(0, 0);
  //lcd.print("New Code Sent");
  //lcd.setCursor(0, 1);
  //lcd.print("Check Telegram");
  //delay(1500);
}

void showEnterPassword() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Enter Password");
  lcd.setCursor(0, 1);
}

void checkPassword() {
  lcd.clear();

  if (enteredPassword == currentPassword) {
    lcd.setCursor(0, 0);
    lcd.print("Verified");
    lcd.setCursor(0, 1);
    lcd.print("Access Granted");

    digitalWrite(lampPin, HIGH);
    delay(3000);
    digitalWrite(lampPin, LOW);

    wrongAttempts = 0;
  } 
  else {
    wrongAttempts++;

    lcd.setCursor(0, 0);
    lcd.print("Incorrect");
    lcd.setCursor(0, 1);
    lcd.print("Try Again");
    delay(1500);

    if (wrongAttempts >= 3) {
  locked = true;
  lockStartMillis = millis();

  alarmBuzzer();

  bot.sendMessage(CHAT_ID, "Alerte: 3 tentatives incorrectes detectees.", "");
}
  }

  enteredPassword = "";
  attemptMessageSent = false;
  showEnterPassword();
}

void handleLockMode() {
  unsigned long elapsed = millis() - lockStartMillis;

  if (elapsed >= lockDuration) {
    locked = false;
    wrongAttempts = 0;
    enteredPassword = "";

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Lock Released");
    delay(1000);

    showEnterPassword();
    return;
  }

  unsigned long remainingSeconds = (lockDuration - elapsed) / 1000;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Locked");
  lcd.setCursor(0, 1);
  lcd.print("Wait: ");
  lcd.print(remainingSeconds);
  lcd.print(" sec");

  delay(500);
  
}
void alarmBuzzer() {
  for (int i = 0; i < 50; i++) {
    digitalWrite(buzzerPin, HIGH);
    delay(100);
    digitalWrite(buzzerPin, LOW);
    delay(100);
  }
}
