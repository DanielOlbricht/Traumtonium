// Traumtonium — Firmware, MIDI-Fassung
//
// Vier Werte als 14-Bit-Controller, alle auf Kanal 1.
//
// Warum keine Kanaele: Eine Live-Spur hat in ihrem Datenmodell kein Kanalfeld.
// Eingehendes MIDI wird auf Kanal 1 normalisiert, bevor es das Geraet erreicht.
// Getestet: ctlin 1 1 im Geraet empfaengt, ctlin 1 2 bleibt stumm. Damit sind
// Kanaele als Unterscheidungsmerkmal unbrauchbar, und Pitch Bend scheidet aus,
// weil es pro Kanal nur einen Bender gibt. Controllernummern ueberleben.
//
// Ein 14-Bit-Controller ist ein Paar: Nummer n traegt die oberen sieben Bit,
// Nummer n+32 die unteren. Erst das obere senden, dann das untere — der
// Empfaenger rechnet, wenn das untere eintrifft.
//
// Die Rohwerte passen unveraendert in 14 Bit, es wird also nicht skaliert.
//
// Werkzeuge -> USB Type muss auf "MIDI" stehen, oder auf "Serial + MIDI".
//
//   CC 16 / 48   Position Manual 1   0 bis 2400
//   CC 17 / 49   Druck    Manual 1   0 bis 500
//   CC 18 / 50   Position Manual 2   0 bis 2400
//   CC 19 / 51   Druck    Manual 2   0 bis 500

const uint8_t CC_POS1   = 16;
const uint8_t CC_DRUCK1 = 17;
const uint8_t CC_POS2   = 18;
const uint8_t CC_DRUCK2 = 19;
const uint8_t KANAL     = 5;

float pitch1_s = 0, press1L_s = 0, press1R_s = 0;
float pitch2_s = 0, press2L_s = 0, press2R_s = 0;
// globale Variablen, da die werte über den loop hinaus überleben sollen.
// sonst wäre pitch1_s immer nur 0.45*pitch1_raw


void sendeWert(int wert, uint8_t ccOben) {
  wert = constrain(wert, 0, 16383);
  usbMIDI.sendControlChange(ccOben,      (wert >> 7) & 0x7F, KANAL);
  usbMIDI.sendControlChange(ccOben + 32,  wert       & 0x7F, KANAL);
}


void setup() {
  analogReadResolution(12);
}

void loop() {
  int pitch1_raw  = map(analogRead(A0), 10,   4090, 0, 2400);
  int press1L_raw = map(analogRead(A1), 62,   1269, 500, 0);
  int press1R_raw = map(analogRead(A2), 51,   1299, 500, 0);
  int pitch2_raw  = map(analogRead(A3), 10,   4090, 0, 2400);
  int press2L_raw = map(analogRead(A4), 59,   1275, 500, 0);
  int press2R_raw = map(analogRead(A5), 56,   1288, 500, 0);

  pitch1_s  = 0.5 * pitch1_s  + 0.5 * pitch1_raw;    //mehr Vergangenheit oder mehr Neuheit (raw)
  press1L_s = 0.5 * press1L_s + 0.5 * press1L_raw;
  press1R_s = 0.5 * press1R_s + 0.5 * press1R_raw;
  pitch2_s  = 0.5 * pitch2_s  + 0.5 * pitch2_raw;
  press2L_s = 0.5 * press2L_s + 0.5 * press2L_raw;
  press2R_s = 0.5 * press2R_s + 0.5 * press2R_raw;

  int press1 = (int)max(press1L_s, press1R_s);
  int press2 = (int)max(press2L_s, press2R_s);

  static int lastPitch1 = 0; //static variablen werden nur beim ersten duchrlauf gesetzt. ab dem zweiten werden die zeilen ignoriert.
  static int lastPitch2 = 0;

  bool silent = (press1 <= 8 && press2 <= 8);
   // schwellenwert sind Empfindlichkeitsstellschrauben, die auch unterschiedlich sein können
   // wenn nicht gedrückt -> True
   // wenn gedrückt -> False
  static bool wasSilent = false;

  if (silent == false) {
    lastPitch1 = (int)pitch1_s;
    lastPitch2 = (int)pitch2_s;
    sendeWert(lastPitch1, CC_POS1);
    sendeWert(press1,     CC_DRUCK1);
    sendeWert(lastPitch2, CC_POS2);
    sendeWert(press2,     CC_DRUCK2);
    usbMIDI.send_now();
    wasSilent = false;
    //else if wird geprüft, wenn if nicht erfüllt ist
  } else if (wasSilent == false) {
    // einmalig beim Loslassen: Position festhalten, Druck auf null
    sendeWert(lastPitch1, CC_POS1);
    sendeWert(0,          CC_DRUCK1);
    sendeWert(lastPitch2, CC_POS2);
    sendeWert(0,          CC_DRUCK2);
    usbMIDI.send_now();
    wasSilent = true;
  }

  // Eingehende Nachrichten verwerfen. Teensy empfiehlt das auch dann, wenn
  // man sie nicht braucht, sonst laeuft der Empfangspuffer voll.
  while (usbMIDI.read()) { }

  delay(5);
}
