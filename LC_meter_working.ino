#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2); // Change to 0x3F if needed

#define analogPin      A0          
#define chargePin      12         
#define dischargePin   9     
#define resistorValue  10000.0F  // Using a 10KΩ resistor
#define buttonpin1 2
#define buttonpin2 3
#define buttonpin3 4
// big cap
unsigned long startTime;
unsigned long elapsedTime;
float microFarads;                
float nanoFarads, miliFarads;
// small cap
const int OUT_PIN = A2;
const int IN_PIN = A3;
const float IN_STRAY_CAP_TO_GND = 24.48;
const float IN_CAP_TO_GND = IN_STRAY_CAP_TO_GND;
const float R_PULLUP = 34.8;
const int MAX_ADC_VALUE = 1023;
// inductance
double pulse, frequency, capacitance, inductance;

/* Datasheet Specification: According to the ATmega328P datasheet, the pull-up resistor is not precisely fixed but is 
guaranteed to be within this range. In practice, it’s often approximated as 30 kΩ to 40 kΩ,
with 34 kΩ being a commonly cited typical value. */
void setup() {
  Serial.begin(115200);
  pinMode(chargePin, OUTPUT);
  digitalWrite(chargePin, LOW);
  lcd.init();
  lcd.backlight();
  pinMode(OUT_PIN, OUTPUT);
  pinMode(IN_PIN, OUTPUT);

  pinMode(11, INPUT);
  pinMode(13, OUTPUT);
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("LC Meter");
  delay(500);
  // button functions
  pinMode(buttonpin1,INPUT);
  pinMode(buttonpin2,INPUT);
  pinMode(buttonpin3,INPUT);

}
void measureInductance() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Inductance Mode");
  

  unsigned long lastDebounceTime1 = 0;
  unsigned long lastDebounceTime2 = 0;
  const unsigned long debounceDelay = 200; // 30ms debounce

  while (1) {
    digitalWrite(13, HIGH);
    delay(5);  // Allow time to charge the inductor
    digitalWrite(13, LOW);
    delayMicroseconds(100); // Ensure resonance measurement

    pulse = pulseIn(11, HIGH, 5000);  // Returns 0 if timeout occurs

    if (pulse > 0) {  // Ensure a valid reading
        capacitance = 1E-7; // 1uF, Replace with actual capacitor value
    
        frequency = 1.E6 / (2 * pulse);
        inductance = 1.0 / (capacitance * frequency * frequency * 4. * 3.14159 * 3.14159);
        // inductance*=10;
        inductance *= 1E9;  // Convert to nanohenries (nH)

        // LCD Output
        lcd.clear();
        
        // Display Frequency
        lcd.setCursor(0, 0);
        if (frequency >= 1E6) {
            lcd.print(frequency / 1E6, 2);
            lcd.print(" MHz");
        } else if (frequency >= 1E3) {
            lcd.print(frequency / 1E3, 2);
            lcd.print(" kHz");
        } else {
            lcd.print(frequency, 2);
            lcd.print(" Hz");
        }

        // Display Inductance
        lcd.setCursor(0, 1);
        if (inductance >= 1E6) {
            lcd.print(inductance / 1E6, 2);
            lcd.print(" mH");
        } else if (inductance >= 1E3) {
            lcd.print(inductance / 1E3, 2);
            lcd.print(" uH");
        } else {
            lcd.print(inductance, 2);
            lcd.print(" nH");
        }

        delay(500); // Adjust delay to stabilize readings
    }

    // Button Press Handling with Debouncing
    if (digitalRead(buttonpin1) == HIGH && (millis() - lastDebounceTime1 > debounceDelay)) {
        lastDebounceTime1 = millis();
        Serial.println("Switching to Capacitance Mode");
        delay(300);
        measureCapacitance();
        break;
    }
    if (digitalRead(buttonpin2) == HIGH && (millis() - lastDebounceTime2 > debounceDelay)) {
        lastDebounceTime2 = millis();
        Serial.println("Switching to Small Capacitance Mode");
        delay(300);
        measureSmallCapacitance();
        break;
    }
  }
}

void measureCapacitance() {
  unsigned long lastDebounceTime2 = 0;
  unsigned long lastDebounceTime3 = 0;
  const unsigned long debounceDelay = 200; // 30ms debounce

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(" Capacitance Mode");


  while(1){
    digitalWrite(chargePin, HIGH);
    startTime = micros();

   while (analogRead(analogPin) < 647) { 
   }

  elapsedTime = micros() - startTime;
  microFarads = (elapsedTime / resistorValue);

  lcd.setCursor(0, 0);
  lcd.print("SCALE:  0.1uF-4F");

  if(microFarads >= 1000){
    miliFarads = microFarads / 1000;
    lcd.setCursor(0, 1);
    lcd.print(miliFarads, 2);
    lcd.print(" mF  ");
  }
  else {
    if (microFarads >= 1.0) {
      lcd.setCursor(0, 1);
      lcd.print(microFarads, 2);
      lcd.print(" uF  ");
    } else {
      nanoFarads = microFarads * 1000.0;
      lcd.setCursor(0, 1);
      lcd.print(nanoFarads, 2);
      lcd.print(" nF  ");
    }
  }

  delay(500);

  digitalWrite(chargePin, LOW);
  pinMode(dischargePin, OUTPUT);
  digitalWrite(dischargePin, LOW);

  unsigned long dischargeStart = millis();
  while (analogRead(analogPin) > 0) {
    if (millis() - dischargeStart > 2000) break; // Timeout after 2 sec
  }

  pinMode(dischargePin, INPUT);
  lcd.setCursor(0, 0);
  lcd.print("DISCHARGING...    ");

 // Button Press Handling with Debouncing
    if (digitalRead(buttonpin2) == HIGH && (millis() - lastDebounceTime2 > debounceDelay)) {
        lastDebounceTime2 = millis();
        Serial.println("Switching to Small Capacitance Mode");
        delay(200);
        measureSmallCapacitance();
        break;
    }
    if (digitalRead(buttonpin3) == HIGH && (millis() - lastDebounceTime3 > debounceDelay)) {
        lastDebounceTime3 = millis();
        Serial.println("Switching to Inductance Mode");
        delay(200);
        measureInductance();
        break;
    }
  }

  }
  
void measureSmallCapacitance() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Small Cap Mode");
  unsigned long lastDebounceTime1 = 0;
  unsigned long lastDebounceTime3 = 0;
  const unsigned long debounceDelay = 200; 

  while(1){
    pinMode(IN_PIN, INPUT);
   digitalWrite(OUT_PIN, HIGH);
   int val = analogRead(IN_PIN);
   digitalWrite(OUT_PIN, LOW);

   if (val < 1000) {
    pinMode(IN_PIN, OUTPUT);
    float capacitance = (float)val * IN_CAP_TO_GND / (float)(MAX_ADC_VALUE - val);

    lcd.setCursor(0, 0);
    lcd.print("Scale:   1nF-1pF");
    lcd.setCursor(0, 1);
    lcd.print(capacitance, 3);
    lcd.setCursor(14, 1);
    lcd.print("pF");
   } 
   else {
    pinMode(IN_PIN, OUTPUT);
    delay(1);
    pinMode(OUT_PIN, INPUT_PULLUP);
    unsigned long u1 = micros();
    unsigned long t;
    int digVal;

    do {
      digVal = digitalRead(OUT_PIN);
      unsigned long u2 = micros();
      t = u2 > u1 ? u2 - u1 : u1 - u2;
    } while ((digVal < 1) && (t < 400000L));

    pinMode(OUT_PIN, INPUT);
    val = analogRead(OUT_PIN);
    digitalWrite(IN_PIN, HIGH);
    int dischargeTime = (int)(t / 1000L) * 5;
    delay(dischargeTime);
    pinMode(OUT_PIN, OUTPUT);
    digitalWrite(OUT_PIN, LOW);
    digitalWrite(IN_PIN, LOW);

    float capacitance = -(float)t / R_PULLUP / log(1.0 - (float)val / (float)MAX_ADC_VALUE);

    lcd.setCursor(0, 0);
    lcd.print("Scale:   1nF-1pF");

    if (capacitance > 1000.0) {
      lcd.setCursor(0, 1);
      lcd.print(capacitance / 1000.0, 2);
      lcd.setCursor(14, 1);
      lcd.print("uF ");
    } else {
      lcd.setCursor(0, 1);
      lcd.print(capacitance);
      lcd.setCursor(14, 1);
      lcd.print("nF");
    }
   // Button Press Handling with Debouncing
   if (digitalRead(buttonpin1) == HIGH && (millis() - lastDebounceTime1 > debounceDelay)) {
        lastDebounceTime1 = millis();
        Serial.println("Switching to Capacitance Mode");
        delay(300);
        measureCapacitance();
        break;
    }
    if (digitalRead(buttonpin3) == HIGH && (millis() - lastDebounceTime3 > debounceDelay)) {
        lastDebounceTime3 = millis();
        Serial.println("Switching to Inductance Mode");
        delay(300);
        measureInductance();
        break;
    }
  }

  //while (micros() % 1000 != 0);
}

  }
  
void loop() {
  static unsigned long lastDebounceTime1 = 0;
  static unsigned long lastDebounceTime2 = 0;
  static unsigned long lastDebounceTime3 = 0;
  const unsigned long debounceDelay = 200; // 50ms debounce time

  if (digitalRead(buttonpin1) == HIGH && (millis() - lastDebounceTime1 > debounceDelay)) {
    lastDebounceTime1 = millis();
    Serial.println("Capacitance Mode");
    measureCapacitance();
  } 
  else if (digitalRead(buttonpin2) == HIGH && (millis() - lastDebounceTime2 > debounceDelay)) {
    lastDebounceTime2 = millis();
    Serial.println("Small Capacitance Mode");
    measureSmallCapacitance();
  } 
  else if (digitalRead(buttonpin3) == HIGH && (millis() - lastDebounceTime3 > debounceDelay)) {
    lastDebounceTime3 = millis();
    Serial.println("Inductance Mode");
    measureInductance();
  }
}







    


    









