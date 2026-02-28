#include <EEPROM.h>

const int pins[] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, A0, A1, A2, A3, A4};
const int numPins = 16;
const int numKeys = 25;

struct KeyConfig {
  byte colA; // Sākuma kontakts
  byte colB; // Velocity kontakts
  byte row;
};

KeyConfig keys[numKeys];
unsigned long startTime[numKeys];
bool noteActive[numKeys];

void setup() {
  Serial.begin(115200);

  // Pārbauda vai atmiņā ir dati (paraksts 0x99 pirmajā baitā)
  if (EEPROM.read(0) != 0x99) {
    runLearning();
  } else {
    EEPROM.get(1, keys);
    // Tikai viens ziņojums, lai neapmulsinātu Python/Rust
    Serial.println("Gatavs! (Suti 'R' lai resetotu)");
  }

  for (int i = 0; i < numPins; i++) pinMode(pins[i], INPUT_PULLUP);
}

void loop() {
  // Pārbauda vai nav saņemta komanda Resetot
  if (Serial.available() > 0) {
    if (Serial.read() == 'R') {
      EEPROM.write(0, 0x00); 
      runLearning();
    }
  }

  // MIDI Skenēšana
  for (int k = 0; k < numKeys; k++) {
    // Skenējam pirmo kontaktu
    pinMode(keys[k].colA, OUTPUT);
    digitalWrite(keys[k].colA, LOW);
    delayMicroseconds(10);
    bool hitA = (digitalRead(keys[k].row) == LOW);
    
    if (hitA && startTime[k] == 0 && !noteActive[k]) {
      startTime[k] = micros();
    }
    pinMode(keys[k].colA, INPUT_PULLUP);

    // Skenējam otro kontaktu
    pinMode(keys[k].colB, OUTPUT);
    digitalWrite(keys[k].colB, LOW);
    delayMicroseconds(10);
    bool hitB = (digitalRead(keys[k].row) == LOW);

    if (hitB && !noteActive[k] && startTime[k] > 0) {
      unsigned long dt = micros() - startTime[k];
      int vel = map(dt, 20000, 1200, 20, 127);
      sendMidi(0x90, 48 + k, constrain(vel, 20, 127));
      noteActive[k] = true;
    }
    pinMode(keys[k].colB, INPUT_PULLUP);

    // Note Off (abi kontakti atlaisti)
    if (!hitA && !hitB && noteActive[k]) {
      sendMidi(0x80, 48 + k, 0);
      noteActive[k] = false;
      startTime[k] = 0;
    }
  }
}

void runLearning() {
  Serial.println("\n--- MACISANAS REZIMS ---");
  for (int k = 0; k < numKeys; k++) {
    Serial.print("Spied taustinu "); Serial.println(k + 1);
    
    bool aFound = false, bFound = false;
    while (!bFound) {
      for (int i = 0; i < numPins; i++) {
        pinMode(pins[i], OUTPUT); digitalWrite(pins[i], LOW);
        for (int j = 0; j < numPins; j++) {
          if (i == j) continue;
          pinMode(pins[j], INPUT_PULLUP);
          if (digitalRead(pins[j]) == LOW) {
            if (!aFound) {
              keys[k].colA = pins[i]; keys[k].row = pins[j]; aFound = true;
              Serial.print("  Atrasts A... "); delay(200);
            } else if (pins[i] != keys[k].colA && pins[j] == keys[k].row) {
              keys[k].colB = pins[i]; bFound = true;
              Serial.println("Atrasts B!");
              while(digitalRead(pins[j]) == LOW); delay(200);
            }
          }
        }
        pinMode(pins[i], INPUT_PULLUP);
      }
    }
  }
  EEPROM.write(0, 0x99);
  EEPROM.put(1, keys);
  Serial.println("SAGLABATS! Aizver Serial Monitor.");
}

void sendMidi(byte s, byte d1, byte d2) {
  Serial.write(s); Serial.write(d1); Serial.write(d2);
}