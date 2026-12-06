#include <SoftwareSerial.h>
#include <Servo.h>

const int BT_RX_PIN = 10;  // zelena, ide na TXD modula
const int BT_TX_PIN = 11;  // plava, ide na RXD modula
const int SERVO_PIN = 9;   // signal (narandzasta) zica servo motora

// shortcut: 360 servo nema senzor polozaja, ugao se pogadja vremenom pa
// s vremenom malo odluta; za tacan polozaj zameniti obicnim 180 servoom (SG90).
const int STOP = 90;          // ako puzi kad stoji, probaj 88..92
const int SPEED = 30;         // koliko od STOP-a (manje = sporije i tacnije)
float MS_PER_DEG_A = 2.5;  // podeseno sa telefona, smer '1'
float MS_PER_DEG_B = 4.4;  // podeseno sa telefona, smer '2'
int STEP_DEG = 35;  // podeseno sa telefona; w / s menja za 5
const int NUDGE_MS = 60;  // korekcija a/b; ispod ~40 ms servo i ne reaguje (puls na 20 ms)

SoftwareSerial bt(BT_RX_PIN, BT_TX_PIN);
Servo servo;
int pos = -35;  // procenjen polozaj; na pocetku stoji na prekidacu, kraj '2'

void moveTo(int target) {
  int diff = target - pos;
  if (diff == 0) return;
  if (diff > 0) {
    servo.write(STOP - SPEED);
    delay(diff * MS_PER_DEG_A);
  } else {
    servo.write(STOP + SPEED);
    delay(-diff * MS_PER_DEG_B);
  }
  servo.write(STOP);
  pos = target;
}

void setup() {
  Serial.begin(9600);
  bt.begin(9600);
  servo.attach(SERVO_PIN);
  servo.write(STOP);
  Serial.println("Servo spreman: 1 / 2 / 0 (sredina)");
}

void loop() {
  if (!bt.available()) return;
  char c = bt.read();
  if (c == '1') moveTo(STEP_DEG);
  else if (c == '2') moveTo(-STEP_DEG);
  else if (c == '0') moveTo(0);
  // korekcija kad odluta: a / b malo pomeri, a polozaj ostaje isti
  else if (c == 'a') { servo.write(STOP - SPEED); delay(NUDGE_MS); servo.write(STOP); }
  // smer 2 je sporiji, pa b traje duze da pomeri isto koliko a
  else if (c == 'b') { servo.write(STOP + SPEED); delay(NUDGE_MS * MS_PER_DEG_B / MS_PER_DEG_A); servo.write(STOP); }
  // podesavanje sa telefona: + / - za smer 2, ] / [ za smer 1 (ne pamti se posle reseta)
  else if (c == '+') MS_PER_DEG_B += 0.2;
  else if (c == '-') MS_PER_DEG_B -= 0.2;
  else if (c == ']') MS_PER_DEG_A += 0.2;
  else if (c == '[') MS_PER_DEG_A -= 0.2;
  // velicina koraka; sledeci 1 / 2 ide do novog kraja
  else if (c == 'w') STEP_DEG += 5;
  else if (c == 's' && STEP_DEG > 5) STEP_DEG -= 5;
  else return;
  Serial.print("primljeno: ");
  Serial.print(c);
  Serial.print("  polozaj: ");
  Serial.print(pos);
  Serial.print("  korak=");
  Serial.print(STEP_DEG);
  Serial.print("  A=");
  Serial.print(MS_PER_DEG_A);
  Serial.print("  B=");
  Serial.println(MS_PER_DEG_B);
}
