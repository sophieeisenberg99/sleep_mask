#include <LiquidCrystal.h>
#include <Wire.h>
#include <Adafruit_NeoPixel.h>


// Pin assignments
#define LED_PIN 9
#define BUZZER_PIN 6
#define MIC_PIN A0
#define NUM_LEDS 4

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Upright angle threshold
const float SIT_UP_ANGLE = 40.0;

// Timing
unsigned long startTime = 0;
const unsigned long fadeDuration = 30000;
const unsigned long alarmTime = 30000;
unsigned long wakeUpTime = 0;
const int WAKE_HOUR = 4;
const int WAKE_MINUTE = 13.2;

bool alarmStarted = false;
bool alarmStopped = false;
bool programRunning = true;

const int rs = 12, en = 11, d4 = 5, d5 = 4, d6 = 3, d7 = 2;  
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

int16_t ax, ay, az, gx, gy, gz;

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  // analogWrite(LED_PIN, 0);

  Wire.beginTransmission(0x68);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);


  strip.begin();
  strip.show();
  strip.setBrightness(0);

    // set up the LCD's number of columns and rows:
  lcd.begin(16, 2);    //Rows,columns
  lcd.clear();        //Clear the display
  lcd.setCursor(0, 0); //Set the starting position of the cursor 
  lcd.print("Wake up at ");
  lcd.print(WAKE_HOUR);
  lcd.print(":");
  if (WAKE_MINUTE < 10) lcd.print("0");
  lcd.print(WAKE_MINUTE);

  // ---- Calculate delay ----
  // Get current time in hours and minutes
  int currentHour = 4;   // Replace with actual Eastern Time hour
  int currentMinute = 13; // Replace with actual minute

  // Convert to milliseconds
  unsigned long currentMillis = millis();
  unsigned long currentTimeMillis = (currentHour * 3600UL + currentMinute * 60UL) * 1000UL;
  unsigned long wakeTimeMillis    = (WAKE_HOUR * 3600UL + WAKE_MINUTE * 60UL) * 1000UL;

  long delayMillis = wakeTimeMillis - currentTimeMillis;
  if (delayMillis < 0) delayMillis += 24UL * 3600UL * 1000UL; // next day

  wakeUpTime = currentMillis + delayMillis;

  // Delay program start until wake-up time
  Serial.print("Delaying program start for (ms): ");
  Serial.println(delayMillis);
  delay(delayMillis);

  // Program start after initial delay
  startTime = millis(); // reset start time after delay
}

void loop() {
  if (!alarmStopped) {
    // mpu.update();

    Wire.beginTransmission(0x68);
    Wire.write(0x3B);
    Wire.endTransmission(false);
    Wire.requestFrom(0x68, 6, true);

    ax = Wire.read() << 8 | Wire.read();
    ay = Wire.read() << 8 | Wire.read();
    az = Wire.read() << 8 | Wire.read();

    // Compute angles (no DMP)
    float pitch = atan2(ay, sqrt(ax * ax + az * az)) * 180.0 / PI;
    float roll  = atan2(-ax, az) * 180.0 / PI;

    int micLevel = analogRead(MIC_PIN);

    unsigned long elapsed = millis() - startTime;

    int brightness = map(elapsed, 0, fadeDuration, 0, 255);
    
    if (elapsed < fadeDuration) {
      strip.setBrightness(brightness);
    } else if (!alarmStopped) {
      strip.setBrightness(255); // full brightness until sit-up
    } else {
      strip.setBrightness(0);   // turn off after sit-up
    }

    uint32_t color = strip.Color(255, 180, 80);
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, color);
    }
    strip.show();


    if (elapsed >= alarmTime && !alarmStopped) {
      alarmStarted = true;
    }

    if (alarmStarted && !alarmStopped) {
      digitalWrite(BUZZER_PIN, HIGH);
    } 

    else {
      digitalWrite(BUZZER_PIN, LOW);
    }


    if (pitch > SIT_UP_ANGLE && alarmStarted) {
      alarmStopped = true;
      analogWrite(LED_PIN, 0);
      digitalWrite(BUZZER_PIN, LOW);
    }


        // ---- LCD display ----
    // Calculate remaining time until wake up
    long remainingMillis = alarmTime - elapsed;
    if (remainingMillis < 0) remainingMillis = 0;

    int hours = remainingMillis / 3600000;             // 1 hour = 3600000 ms
    int minutes = (remainingMillis / 60000) % 60;     // remainder minutes
    int seconds = (remainingMillis / 1000) % 60;

    lcd.setCursor(0, 0);
    lcd.print("Wake in ");
    if (hours > 0) {
      lcd.print(hours);
      lcd.print(":");
    }
    lcd.print(minutes);
    lcd.print(":");
    if (seconds < 10) lcd.print("0");
    lcd.print(seconds);
    lcd.print("   ");
    

    static int snoreCount = 0;
    if (micLevel > 115 && !alarmStarted) {  
      snoreCount++;
    }
    int sleepScore = 100 - snoreCount;
    if (sleepScore < 0) sleepScore = 0;

    lcd.setCursor(0, 1);
    lcd.print("Score: ");
    lcd.print(sleepScore);
    lcd.print("   "); // clear leftover digits



    Serial.print("Time: "); Serial.print(elapsed);
    Serial.print(" | Mic: "); Serial.print(micLevel);
    Serial.print(" | Pitch: "); Serial.print(pitch);
    Serial.print(" | Roll: "); Serial.print(roll);
    Serial.print(" | LED: "); Serial.print(brightness);
    Serial.print(" | Buzzer: ");
    Serial.println(alarmStarted && !alarmStopped ? "ON" : "OFF");

    delay(300);
  }
}
