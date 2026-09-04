
#include <Adafruit_NeoPixel.h>

#define S2 25
#define S3 16
#define sensorOUT 13

#define PIN_NEO_PIXEL  17  // The ESP32 pin GPIO16 connected to NeoPixel
#define NUM_PIXELS     5  // The number of LEDs (pixels) on NeoPixel

Adafruit_NeoPixel NeoPixel(NUM_PIXELS, PIN_NEO_PIXEL, NEO_GRB + NEO_KHZ800);

#define BUZZER_PIN 19  // ESP32 pin GPIO18 connected to piezo buzzer

#define BPM 196 /*BPM of melody*/

int beat = round(60000/BPM);

// notes in the melody: Naruto filler music
int melody[] = {  // 1 denotes rest

  1
};

// note durations: # of beats for each note
float noteDurations[] = {
  1, 0.7, 0.3,
  0.5, 1, 3.5,
  1, 0.7, 0.3, 1,
  1, 0.7, 1.3, 3,
  1, 0.7, 0.3,
  0.5, 1, 3.5,
  1, 1, 1,
  1, 1, 3,
  1
};

struct ColourRGB {
  int r;
  int g;
  int b;
};

struct ColourRGB MAX;
struct ColourRGB MIN;

struct ColourEntry {
  String name;
  ColourRGB rgbVals;
  ColourRGB rgbDisp;
};

// Colour table - values filled during calibration
// Update colour table to 7 entries
ColourEntry colourTable[] = {
  {"RED",    {0, 0, 0}},
  {"BLUE",   {0, 0, 0}},
  {"GREEN",  {0, 0, 0}},
  {"YELLOW", {0, 0, 0}},
  {"NONE",   {0, 0, 0}},
  {"BLACK",  {0, 0, 0}},
};

const int NUM_COLOURS = 6;  // Update count

// Distance threshold for colour matching
// Lower = stricter matching, Higher = more forgiving
// Tune this based on testing!
const unsigned long MATCH_THRESHOLD = 50000;

int readRed() {
  // Select red filter (S2=LOW, S3=LOW)
  digitalWrite(S2, LOW);
  digitalWrite(S3, LOW);
  delay(10);  // Filter switching delay
  return pulseIn(sensorOUT, LOW);
}

int readGreen() {
  // Select green filter (S2=HIGH, S3=HIGH)
  digitalWrite(S2, HIGH);
  digitalWrite(S3, HIGH);
  delay(10);
  return pulseIn(sensorOUT, LOW);
}

int readBlue() {
  // Select blue filter (S2=LOW, S3=HIGH)
  digitalWrite(S2, LOW);
  digitalWrite(S3, HIGH);
  delay(10);
  return pulseIn(sensorOUT, LOW);
}

// ─────────────────────────────────────────
//  COLOUR MATCHING (RMS Distance)
// ─────────────────────────────────────────

String colourMatch(int r, int g, int b) {
  unsigned long minDistance = 999999999;
  int bestMatch = NUM_COLOURS - 1;  // default to "NONE"
  
  // Find closest colour in table
  for (int i = 0; i < NUM_COLOURS - 1; i++) {  // skip "NONE" entry
    // Calculate squared Euclidean distance in RGB space
    // No need for sqrt - we're just comparing relative distances
    long dr = colourTable[i].rgbVals.r - r;
    long dg = colourTable[i].rgbVals.g - g;
    long db = colourTable[i].rgbVals.b - b;
    
    unsigned long distance = (dr * dr) + (dg * dg) + (db * db);
    
    if (distance < minDistance) {
      minDistance = distance;
      bestMatch = i;
    }
    
    // Perfect match - no need to search further
    if (distance == 0) break;
  }
  
  // Only return a match if distance is below threshold
  // This prevents false matches when seeing unexpected colours
  if (minDistance < MATCH_THRESHOLD) {
    return colourTable[bestMatch].name;
  }
  
  return "NONE";
}

// ─────────────────────────────────────────
//  CALIBRATION FUNCTIONS
// ─────────────────────────────────────────

void calibrateColour(int colourIndex, String colourName) {
  Serial.printf("Place robot over %s in 3 seconds...\n", colourName.c_str());
  
  // Countdown with LED flashes
  for (int i = 0; i < 3; i++) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println();
  
  Serial.printf("Reading %s values...\n", colourName.c_str());
  
  // Take multiple samples and average
  int sumR = 0, sumG = 0, sumB = 0, R = 0, G = 0, B = 0;
  int samples = 50;
  
  for (int i = 0; i < samples; i++) {
    R = readRed();
    sumR += R;
    if(MIN.r > R){
      MIN.r = R;
    }
    if(MAX.r < R){
      MAX.r = R;
    }
    G = readGreen();
    sumG += G;
    if(MIN.g > G){
      MIN.g = G;
    }
    if(MAX.g < G){
      MAX.g = G;
    }
    B = readBlue();
    sumB += B;
    if(MIN.b > B){
      MIN.b = B;
    }
    if(MAX.b < B){
      MAX.b = B;
    }
    delay(10);
  }
  
  // Store average values in colour table
  colourTable[colourIndex].rgbVals.r = sumR / samples;
  colourTable[colourIndex].rgbVals.g = sumG / samples;
  colourTable[colourIndex].rgbVals.b = sumB / samples;

  colourTable[colourIndex].rgbDisp.r = map(sumR / samples, MIN.r, MAX.r, 0, 255);
  colourTable[colourIndex].rgbDisp.g = map(sumG / samples, MIN.g, MAX.g, 0, 255);
  colourTable[colourIndex].rgbDisp.b = map(sumB / samples, MIN.b, MAX.b, 0, 255);
  
  Serial.printf("%s calibrated: R=%d G=%d B=%d\n\n", 
                colourName.c_str(),
                colourTable[colourIndex].rgbDisp.r,
                colourTable[colourIndex].rgbDisp.g,
                colourTable[colourIndex].rgbDisp.b);
}

void calibrateAllColours() {
  Serial.println("\n=== STARTING COLOUR CALIBRATION ===");
  Serial.println("Print 'Colour Samples.pdf' from Moodle");
  Serial.println("Position robot over each colour when prompted\n");
  
  delay(2000);
  
  calibrateColour(0, "RED");
  calibrateColour(1, "BLUE");
  calibrateColour(2, "GREEN");
  calibrateColour(3, "YELLOW");
  calibrateColour(4, "NONE");
  calibrateColour(5, "BLACK");
  
  Serial.println("=== CALIBRATION COMPLETE ===");
  
  // Print summary
  Serial.println("\nCalibrated values:");
  for (int i = 0; i < NUM_COLOURS; i++) {
    Serial.printf("  %s: R=%d G=%d B=%d\n",
                  colourTable[i].name.c_str(),
                  colourTable[i].rgbDisp.r,
                  colourTable[i].rgbDisp.g,
                  colourTable[i].rgbDisp.b);
  }
  Serial.println();
}

void redTask(){
  Serial.print("Red detected");
  Serial.println("NeoPixel light show starting");
  NeoPixel.clear();
  NeoPixel.setBrightness(200);
  for (int i = 0; i < 8; i++) { /*Cycles red pixel through strip*/
    for (int j = 0; j < 8; j++) {
      NeoPixel.setPixelColor(i, NeoPixel.Color(255, 0, 0));
      NeoPixel.show();
      if (j != i) {
        NeoPixel.setPixelColor(j, NeoPixel.Color(0, 0, 0));
        NeoPixel.show();
      }
    }
    delay(312);
  }
  delay(10);
  NeoPixel.clear();
  for (int i = 0; i < 8; i++) { /*Cycles yellow pixel through strip*/
    for (int j = 0; j < 8; j++) {
      NeoPixel.setPixelColor(i, NeoPixel.Color(255, 255, 0));
      NeoPixel.show();
      if (j != i) {
        NeoPixel.setPixelColor(j, NeoPixel.Color(0, 0, 0));
        NeoPixel.show();
      }
    }
    delay(312);
  }
  delay(10);
  NeoPixel.clear();
  for (int i = 0; i < 8; i++) { /*Cycles blue pixel through strip*/
    for (int j = 0; j < 8; j++) {
      NeoPixel.setPixelColor(i, NeoPixel.Color(0, 0, 255));
      NeoPixel.show();
      if (j != i) {
        NeoPixel.setPixelColor(j, NeoPixel.Color(0, 0, 0));
        NeoPixel.show();
      }
    }
    delay(312);
  }
  delay(10);
  NeoPixel.clear();
  for (int i = 0; i < 8; i++) { /*Cycles green pixel through strip*/
    for (int j = 0; j < 8; j++) {
      NeoPixel.setPixelColor(i, NeoPixel.Color(0, 255, 0));
      NeoPixel.show();
      if (j != i) {
        NeoPixel.setPixelColor(j, NeoPixel.Color(0, 0, 0));
        NeoPixel.show();
      }
    }
    delay(312);
  }
  delay(10);
  NeoPixel.clear();
  for (int i = 0; i < 8; i++) { /*Cycles white pixel through strip*/
    for (int j = 0; j < 8; j++) {
      NeoPixel.setPixelColor(i, NeoPixel.Color(255, 255, 255));
      NeoPixel.show();
      if (j != i) {
        NeoPixel.setPixelColor(j, NeoPixel.Color(0, 0, 0));
        NeoPixel.show();
      }
    }
    delay(312);
  }
  NeoPixel.clear();
  NeoPixel.show();
  Serial.println("Lights off");
}

void blueTask(){
  Serial.print("Blue detected");
  Serial.println("buzzer playing");
  int size = sizeof(noteDurations) / sizeof(int);
  for (int thisNote = 0; thisNote < size; thisNote++) {
    int t = beat * noteDurations[thisNote];
    int pauseBetweenNotes = t * 1.30;
    int n = melody[thisNote];
    if (n != 1) {
      tone(BUZZER_PIN, n, t);
      delay(pauseBetweenNotes);
      noTone(BUZZER_PIN);
    } else {
      noTone(BUZZER_PIN);
      delay(t);
    }
  }
  Serial.println("buzzer off");
}

void greenTask(){
  Serial.println("Green detected, Emergency Stoping...");
  delay(3000);
  Serial.println("Car driving again");
}

void yellowTask(){
  Serial.println("Yellow detected, turning 180 degrees");
  delay(500);
  Serial.println("Car driving again");
}

void blackTask(){
  Serial.println("Following black line...");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Configure sensor control pins
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);
  pinMode(sensorOUT, INPUT);
  pinMode(PIN_NEO_PIXEL, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  NeoPixel.begin();
  
  delay(2000);
  
  // Run calibration sequence
  calibrateAllColours();
  
  Serial.println("\nCalibration complete! Starting colour detection...\n");
}

void loop() {
  // Read current RGB values
  int r = readRed();
  int g = readGreen();
  int b = readBlue();
  bool colourState = false;
  
  // Find closest matching colour
  String detectedColour = colourMatch(r, g, b);

  Serial.println(detectedColour);

  if(detectedColour != "NONE"){
    colourState = true;
  }

  if(colourState){
    colourTask(detectedColour, colourState);
  }
  else{
    Serial.println("No colour detected");
  }

}

void colourTask(String colour, bool state){
  if(!state){
    return;
  }
  else if(colour == "RED"){
    redTask();
  }
  else if(colour == "BLUE"){
    blueTask();
  }
  else if(colour == "GREEN"){
    greenTask();
  }
  else if(colour == "YELLOW"){
    yellowTask();
  }
}
