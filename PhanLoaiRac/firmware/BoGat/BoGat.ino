// SPDX-License-Identifier: MIT
// Arduino Uno R3 or classic Nano (ATmega328P), two positional hobby servos.
#include <Servo.h>
#include <string.h>

const byte CHUTE_PIN = 9;
const byte GATE_PIN = 10;
const byte ANGLE[3] = {40, 90, 140};
const byte CLOSED = 35;
const byte OPEN = 95;
const unsigned long AIM_MS = 550, DROP_MS = 650, CLOSE_MS = 450;

Servo chute, gate;
enum Phase { BOOTING, IDLE, AIMING, RELEASING, CLOSING };
Phase phase = BOOTING;
unsigned long since = 0;
byte activeBin = 0;
char input[20];
byte used = 0;
bool overflow = false;

void go(Phase next) {
    phase = next;
    since = millis();
}

void setup() {
    Serial.begin(115200);
    gate.write(CLOSED);
    chute.write(ANGLE[1]);
    gate.attach(GATE_PIN);
    chute.attach(CHUTE_PIN);
    go(BOOTING);
    Serial.println(F("RAC1 BOOT"));
}

void handleLine() {
    if (!strcmp(input, "HELLO")) {
        if (phase == IDLE)
            Serial.println(F("RAC1 READY"));
        else
            Serial.println(F("BUSY"));
        return;
    }
    if (strlen(input) != 6 || strncmp(input, "SORT ", 5) || input[5] < '1' || input[5] > '3') {
        Serial.println(F("ERR"));
        return;
    }
    if (phase != IDLE) {
        Serial.println(F("BUSY"));
        return;
    }
    activeBin = input[5] - '0';
    chute.write(ANGLE[activeBin - 1]);
    go(AIMING);
}

void loop() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n') {
            if (overflow)
                Serial.println(F("ERR"));
            else if (used) {
                input[used] = '\0';
                handleLine();
            }
            used = 0;
            overflow = false;
        } else if (c != '\r') {
            if (used < sizeof(input) - 1 && c >= 32 && c <= 126)
                input[used++] = c;
            else
                overflow = true;
        }
    }
    unsigned long elapsed = millis() - since;
    if (phase == BOOTING && elapsed >= 700)
        go(IDLE);
    else if (phase == AIMING && elapsed >= AIM_MS) {
        gate.write(OPEN);
        go(RELEASING);
    } else if (phase == RELEASING && elapsed >= DROP_MS) {
        gate.write(CLOSED);
        go(CLOSING);
    } else if (phase == CLOSING && elapsed >= CLOSE_MS) {
        Serial.print(F("DONE "));
        Serial.println(activeBin);
        go(IDLE);
    }
}
