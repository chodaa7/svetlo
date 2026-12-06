#include <Servo.h>
// test: isti signal na svim slobodnim pinovima, da nadjemo gde je servo
const int pins[] = {2, 3, 4, 5, 6, 7, 8, 9, 12};
const int N = sizeof(pins) / sizeof(pins[0]);
Servo s[N];

void setup() {
  Serial.begin(9600);
  for (int i = 0; i < N; i++) s[i].attach(pins[i]);
  Serial.println("sweep test");
}

void loop() {
  for (int i = 0; i < N; i++) s[i].write(0);
  delay(1500);
  for (int i = 0; i < N; i++) s[i].write(180);
  delay(1500);
}
