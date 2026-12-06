#include <SoftwareSerial.h>

const int BT_RX_PIN = 10;  // zelena, ide na TXD modula
const int BT_TX_PIN = 11;  // plava, ide na RXD modula

SoftwareSerial bt(BT_RX_PIN, BT_TX_PIN);

void setup() {
  Serial.begin(9600);
  bt.begin(9600);  // HC-05/HC-06 fabricki rade na 9600
  Serial.println("BT test spreman. Kucaj ovde ili posalji sa telefona.");
}

void loop() {
  // most: sve sa telefona ide na Serial Monitor i obrnuto
  if (bt.available()) Serial.write(bt.read());
  if (Serial.available()) bt.write(Serial.read());

  // test smera Arduino -> telefon: ping na svake 2 s
  static unsigned long last = 0;
  if (millis() - last > 2000) {
    last = millis();
    bt.print("ping ");
    bt.println(last / 1000);
  }
}
