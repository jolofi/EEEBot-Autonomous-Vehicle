
// define the three logic board input pins
#define X 16
#define Y 17
#define Z 4

void setup() {
  Serial.begin(9600);

  // define the pins as outputs from the ESP32
  pinMode(X, OUTPUT);
  pinMode(Y, OUTPUT);
  pinMode(Z, OUTPUT);
}

void loop() {
  for (int i = 5; i >= 0; i--){
    digitalWrite(X, (i >> 2) & 1);  // shift to find the most significant bit
    digitalWrite(Y, (i >> 1) & 1);
    digitalWrite(Z, (i >> 0) & 1);  // shift to find the least significant bit

    Serial.println(i);  // print the value for debugging

    delay(1000);  // wait 1 second
  }
}
