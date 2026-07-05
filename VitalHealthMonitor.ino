#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>
#include "MAX30105.h"
#include "spo2_algorithm.h"
#include <Adafruit_BMP280.h>

MAX30105 particleSensor;
Adafruit_BMP280 bmp;

// OLED setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Use uint32_t as required by MAX3010x library
uint32_t irBuffer[100];   // Infrared LED sensor data
uint32_t redBuffer[100];  // Red LED sensor data
int bufferLength = 100;

int32_t spo2;
int8_t validSPO2;
int32_t heartRate;
int8_t validHeartRate;

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // Initialize OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED init failed");
    for (;;);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(10, 25);
  display.println("Initializing...");
  display.display();

  // Initialize MAX30102
  if (!particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    Serial.println("MAX30102 not found. Check wiring!");
    display.clearDisplay();
    display.setCursor(0, 25);
    display.println("MAX30102 Not Found");
    display.display();
    while (1);
  }

  // Configure MAX30102
  particleSensor.setup(); // default: 69 samples per second, LED mode = Red+IR
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeIR(0x0A);

  // Initialize BMP280
  if (!bmp.begin(0x76)) {
    Serial.println("BMP280 not found!");
    display.clearDisplay();
    display.setCursor(0, 25);
    display.println("BMP280 Not Found");
    display.display();
    while (1);
  }

  display.clearDisplay();
  display.setCursor(25, 25);
  display.println("Ready...");
  display.display();
  delay(1000);
}

void loop() {
  // --- Read Heart Rate and SpO2 ---
  for (byte i = 0; i < bufferLength; i++) {
    while (particleSensor.available() == false) particleSensor.check();
    redBuffer[i] = particleSensor.getRed();
    irBuffer[i] = particleSensor.getIR();
    particleSensor.nextSample();
  }

  // Calculate HR and SpO2
  maxim_heart_rate_and_oxygen_saturation(irBuffer, bufferLength, redBuffer,
                                         &spo2, &validSPO2, &heartRate, &validHeartRate);

  // --- Read Temperature ---
  float temperatureC = bmp.readTemperature();

  // --- Display on OLED ---
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("HR: ");
  if (validHeartRate)
    display.println(heartRate);
  else
    display.println("--");

  display.setCursor(0, 16);
  display.print("SpO2: ");
  if (validSPO2)
    display.println(spo2);
  else
    display.println("--");

  display.setCursor(0, 32);
  display.print("Temp: ");
  display.print(temperatureC, 1);
  display.println(" C");

  display.display();

  // --- Send to Serial (LabVIEW compatible) ---
  Serial.print(heartRate);
  Serial.print(",");
  Serial.print(spo2); 
  Serial.print(",");
  Serial.println(temperatureC);

  delay(10); // 1 sec delay between readings
}