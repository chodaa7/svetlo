#include <SoftwareSerial.h>
SoftwareSerial bt(10, 9);
// samo slusa modul, nista mu ne salje
void setup() { Serial.begin(9600); bt.begin(9600); Serial.println("samo slusam"); }
void loop() { if (bt.available()) Serial.write(bt.read()); }
