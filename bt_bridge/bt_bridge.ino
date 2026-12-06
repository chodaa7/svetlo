#include <SoftwareSerial.h>

const int BT_RX_PIN = 10;  // zelena, ide na TXD modula
const int BT_TX_PIN = 11;  // plava, ide na RXD modula

SoftwareSerial bt(BT_RX_PIN, BT_TX_PIN);

// cist most racunar <-> BT modul, za AT komande
void setup() {
  Serial.begin(9600);
  bt.begin(9600);
  Serial.println("most spreman");
}

void loop() {
  if (bt.available()) Serial.write(bt.read());
  if (Serial.available()) {
    char c = Serial.read();
    Serial.write(c);  // eho: vidimo da je stiglo sa racunara
    bt.write(c);
  }
}
