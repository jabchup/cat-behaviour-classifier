#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>

const int buzzerPin = 13;

// Note frequencies (Hz)
#define NOTE_E4  330
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_D5  587
#define NOTE_E5  659

inline void jigglyPuff() {
    int melody[] = {
        NOTE_E4, NOTE_A4, NOTE_B4, NOTE_A4,
        NOTE_C5, NOTE_B4, NOTE_A4, NOTE_G4,
        NOTE_E4, NOTE_D5, NOTE_C5, NOTE_B4,
        NOTE_A4, NOTE_B4, NOTE_C5, NOTE_E5
    };
    int durations[] = {
        400, 400, 400, 400,
        400, 400, 400, 400,
        400, 400, 400, 400,
        400, 400, 400, 800
    };
    int notes = sizeof(melody) / sizeof(melody[0]);
    for (int i = 0; i < notes; i++) {
        tone(buzzerPin, melody[i], durations[i]);
        delay(durations[i] * 1.2);
        noTone(buzzerPin);
    }
}

#endif
