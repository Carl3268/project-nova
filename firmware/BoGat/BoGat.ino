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

// Active-low break-beam output. Ground D4 at boot only for the legacy timed mode.
const byte BEAM_PIN = 2;
const byte BYPASS_PIN = 4;
const unsigned long FILTER_MS = 6;
const unsigned long CONFIRM_MS = 1200;
bool requireBeam, rawBlocked, blocked, interrupted, passed;
unsigned long changedAt;

enum Phase { BOOTING, IDLE, AIMING, RELEASING, CLOSING, FAULT };

void sampleBeam() {
    bool sample = digitalRead(BEAM_PIN) == LOW;
    if (sample != rawBlocked) {
        rawBlocked = sample;
        changedAt = millis();
    }
    if (millis() - changedAt >= FILTER_MS)
        blocked = rawBlocked;
}

Servo chute, gate;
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
    pinMode(BEAM_PIN, INPUT_PULLUP);
    pinMode(BYPASS_PIN, INPUT_PULLUP);
    requireBeam = digitalRead(BYPASS_PIN) == HIGH;
    sampleBeam();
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
            Serial.println(requireBeam ? F("RAC1 SENSOR") : F("RAC1 READY"));
        else if (phase == FAULT)
            Serial.println(F("ERR RESET"));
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
    if (requireBeam && (blocked || rawBlocked)) {
        Serial.println(F("ERR BLOCKED"));
        return;
    }
    activeBin = input[5] - '0';
    chute.write(ANGLE[activeBin - 1]);
    go(AIMING);
}

void loop() {
    sampleBeam();
    // Limit input processing so sensor sampling and servo timing keep running.
    for (byte n = 0; n < 16 && Serial.available(); ++n) {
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
    if (phase == RELEASING || phase == CLOSING) {
        if (blocked)
            interrupted = true;
        else if (interrupted && !rawBlocked)
            passed = true;
    }
    unsigned long elapsed = millis() - since;
    if (phase == BOOTING && elapsed >= 700)
        go(IDLE);
    else if (phase == AIMING && elapsed >= AIM_MS) {
        if (requireBeam && (blocked || rawBlocked)) {
            Serial.println(F("ERR BLOCKED"));
            go(FAULT);
            return;
        }
        interrupted = passed = false;
        gate.write(OPEN);
        go(RELEASING);
    } else if (phase == RELEASING && elapsed >= DROP_MS) {
        gate.write(CLOSED);
        go(CLOSING);
    } else if (phase == CLOSING && elapsed >= CLOSE_MS) {
        if (requireBeam && (!passed || blocked || rawBlocked)) {
            if (elapsed < CONFIRM_MS)
                return;
            Serial.println(interrupted ? F("ERR BLOCKED") : F("ERR NO_DROP"));
            go(FAULT);
            return;
        }
        Serial.print(F("DONE "));
        Serial.println(activeBin);
        go(IDLE);
    }
}
