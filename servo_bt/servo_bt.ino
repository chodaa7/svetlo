#include <SoftwareSerial.h>
#include <Servo.h>
#include <IRremote.hpp>  // koristi Timer2, Servo koristi Timer1: ne smetaju jedno drugom

const int BT_RX_PIN = 10;  // zelena, ide na TXD modula
const int BT_TX_PIN = 11;  // plava, ide na RXD modula
const int SERVO_PIN = 9;   // signal (narandzasta) zica servo motora
const int IR_PIN = 4;      // OUT nozica IR prijemnika (VS1838B)
// 5V i GND pinovi su zauzeti; prijemnik trosi ~1.5 mA pa ga napajaju susedni pinovi
const int IR_GND_PIN = 3;  // srednja nozica
const int IR_VCC_PIN = 2;  // nozica do D2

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

// "Car MP3" daljinski (NEC): kod dugmeta -> ista komanda kao sa telefona
char irToChar(uint8_t code) {
  switch (code) {
    case 0x0C: return '1';  // 1 = upali
    case 0x18: return '2';  // 2 = ugasi
    case 0x16: return '0';  // 0 = sredina
    case 0x07: return 'a';  // VOL- = korekcija a
    case 0x15: return 'b';  // VOL+ = korekcija b
    default: return 0;
  }
}

void setup() {
  Serial.begin(9600);
  bt.begin(9600);
  pinMode(IR_GND_PIN, OUTPUT);
  digitalWrite(IR_GND_PIN, LOW);
  pinMode(IR_VCC_PIN, OUTPUT);
  digitalWrite(IR_VCC_PIN, HIGH);
  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);
  servo.attach(SERVO_PIN);
  servo.write(STOP);
  Serial.println("Servo spreman: 1 / 2 / 0 (sredina)");
}

void loop() {
  char c;
  if (bt.available()) {
    c = bt.read();
  } else if (IrReceiver.decode()) {
    uint8_t code = IrReceiver.decodedIRData.command;
    // drzanje dugmeta salje "ponovi" signale: reaguj samo na prvi pritisak
    bool repeat = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
    IrReceiver.resume();
    if (repeat) return;
    c = irToChar(code);
    if (!c) {
      Serial.print("IR nepoznat kod: 0x");  // za dodavanje novih dugmica
      Serial.println(code, HEX);
      return;
    }
  } else {
    return;
  }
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
