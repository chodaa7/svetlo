// dijagnostika IR prijemnika: trazi gde je i kako je okrenut na GND / D2..D5
// proba svaku kombinaciju OUT/VCC na D2..D5, a GND na D2..D5 ili na pravom GND pinu (-1)
// ispravan raspored: OUT mirno = 1, a pri pritisku daljinskog "promena" skoci
const int P[] = {2, 3, 4, 5};
const int N = 4;

void setPower(int gnd, int vcc) {
  if (gnd >= 0) { pinMode(gnd, OUTPUT); digitalWrite(gnd, LOW); }
  pinMode(vcc, OUTPUT); digitalWrite(vcc, HIGH);
}

void off() { for (int i = 0; i < N; i++) pinMode(P[i], INPUT); }

void setup() { Serial.begin(9600); off(); }

void loop() {
  for (int o = 0; o < N; o++)
    for (int v = 0; v < N; v++)
      for (int g = -1; g < N; g++) {
        if (v == o || g == o || g == v) continue;
        int out = P[o], vcc = P[v], gnd = g < 0 ? -1 : P[g];
        off();
        pinMode(out, INPUT);
        setPower(gnd, vcc);
        delay(200);
        unsigned long start = millis();
        int last = digitalRead(out), changes = 0;
        long ones = 0, samples = 0;
        while (millis() - start < 1500) {
          int x = digitalRead(out);
          if (x != last) { changes++; last = x; }
          ones += x; samples++;
        }
        Serial.print("OUT=D"); Serial.print(out);
        Serial.print(" VCC=D"); Serial.print(vcc);
        Serial.print(" GND="); if (gnd < 0) Serial.print("GND"); else { Serial.print("D"); Serial.print(gnd); }
        Serial.print("  mirno1="); Serial.print(100L * ones / samples);
        Serial.print("%  promena="); Serial.println(changes);
      }
  off();
  Serial.println("---");
}
