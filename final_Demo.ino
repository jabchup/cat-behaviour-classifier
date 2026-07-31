#include "config.h"
#include "secrets.h"
#include "lora.h"
#include "inference.h"
#include "buzzer.h"

void setup()
{
    Serial.begin(115200);
    while (!Serial);
    Serial.println("Edge Impulse Inferencing Demo");

    pinMode(LEDR, OUTPUT);
    pinMode(LEDG, OUTPUT);
    pinMode(LED, OUTPUT);
    pinMode(buzzerPin, OUTPUT);

    lora_setup();
    inference_setup();
}

void loop()
{
    int status = run_inference();
    lora_send(status);
}