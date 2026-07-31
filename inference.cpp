#include <Arduino.h>
#include <IRP5_project_inferencing.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include "config.h"
#include "inference.h"

Adafruit_MPU6050 mpu;

static bool debug_nn = false; // Set this to true to see e.g. features generated from the raw signal

float ei_get_sign(float number) {
    return (number >= 0.0) ? 1.0 : -1.0;
}

void inference_setup() {
    
    if (!mpu.begin()) {
        Serial.println("Failed to find MPU6050 chip");
        while (1) {
            delay(10);
        }
    }
    Serial.println("MPU6050 Found!");

   mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
   Serial.print("Accelerometer range set to: ");
   switch (mpu.getAccelerometerRange()) {
    
    case MPU6050_RANGE_2_G:
    Serial.println("+-2G");
    break;
    case MPU6050_RANGE_4_G:
    Serial.println("+-4G");
    break;
    case MPU6050_RANGE_8_G:
    Serial.println("+-8G");
    break;
    case MPU6050_RANGE_16_G:
    Serial.println("+-16G");
    break;
  }
  
  mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);
  Serial.print("Filter bandwidth set to: ");
  switch (mpu.getFilterBandwidth()) {
    
    case MPU6050_BAND_260_HZ:
    Serial.println("260 Hz");
    break;
    case MPU6050_BAND_184_HZ:
    Serial.println("184 Hz");
    break;
    case MPU6050_BAND_94_HZ:
    Serial.println("94 Hz");
    break;
    case MPU6050_BAND_44_HZ:
    Serial.println("44 Hz");
    break;
    case MPU6050_BAND_21_HZ:
    Serial.println("21 Hz");
    break;
    case MPU6050_BAND_10_HZ:
    Serial.println("10 Hz");
    break;
    case MPU6050_BAND_5_HZ:
    Serial.println("5 Hz");
    break;
  }
  
  Serial.println("");
  delay(100);



    /*LIS.begin(Wire, 0x19); //IIC init
    delay(100);
    LIS.setOutputDataRate(LIS3DHTR_DATARATE_100HZ);
    LIS.setHighSolution(true); //High solution enable*/

    if (EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME != 3) {
        ei_printf("ERR: EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME should be equal to 3 (the 3 sensor axes)\n");
        return;
    }
}

int run_inference() {

    int statusEsp32 = 0;

    ei_printf("\nStarting inferencing in 2 seconds...\n");
    delay(1000);
    ei_printf("Starting inferencing in 1 seconds...\n");
    delay(1000);
    ei_printf("Sampling...\n");

    // Allocate a buffer here for the values we'll read from the IMU
    float buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE] = { 0 };

    for (size_t ix = 0; ix < EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE; ix += 3) {
        // Determine the next tick (and then sleep later)
        uint64_t next_tick = micros() + (EI_CLASSIFIER_INTERVAL_MS * 1000);

        sensors_event_t a, g, temp;
        mpu.getEvent(&a, &g, &temp);
        buffer[ix + 0] = a.acceleration.x;
        buffer[ix + 1] = a.acceleration.y;
        buffer[ix + 2] = a.acceleration.z;

        for (int i = 0; i < 3; i++) {
            if (fabs(buffer[ix + i]) > MAX_ACCEPTED_RANGE) {
                buffer[ix + i] = ei_get_sign(buffer[ix + i]) * MAX_ACCEPTED_RANGE;
            }
        }

        delayMicroseconds(next_tick - micros());
    }
    

    // Turn the raw buffer in a signal which we can the classify
    signal_t signal;
    int err = numpy::signal_from_buffer(buffer, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);
    if (err != 0) {
        ei_printf("Failed to create signal from buffer (%d)\n", err);
        // CHANGED: bare return; is invalid in a function returning int — must return a value
        // return;
        return 0;
    }

    // Run the classifier
    ei_impulse_result_t result = { 0 };

    err = run_classifier(&signal, &result, debug_nn);
    if (err != EI_IMPULSE_OK) {
        ei_printf("ERR: Failed to run classifier (%d)\n", err);
        // CHANGED: bare return; is invalid in a function returning int — must return a value
        // return;
        return 0;
    }

    // print the predictions
    ei_printf("Predictions ");
    ei_printf("(DSP: %d ms., Classification: %d ms., Anomaly: %d ms.)",
        result.timing.dsp, result.timing.classification, result.timing.anomaly);
    ei_printf(": \n");

    float maxp = 0.0, tempa;
    int imax = 0;
    for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
        tempa = result.classification[ix].value;
        ei_printf("    %s: %.5f\n", result.classification[ix].label, result.classification[ix].value);
        if(result.classification[ix].value > maxp) {
            maxp = tempa;
            imax = ix;
        }
    }

    if(maxp > CONFIDENCE_THRESHOLD) {
        ei_printf("RESULT = %s\n", result.classification[imax].label);
    }
    else {
        ei_printf("RESULT is uncertain.\n");
    }

    // ADDED: statusEsp32 was never assigned a value — would always return 0.
    // Maps the classifier label to an integer code for LoRa transmission.
    // NOTE: uses == pointer comparison (same as original code). This works on most
    // Arduino/ESP32 compilers because identical string literals share the same address,
    // but strcmp() would be the safer/correct approach.
    if (result.classification[imax].label == "cat_Happy") {
        statusEsp32 = 1;
    } else if (result.classification[imax].label == "cat_Distress") {
        statusEsp32 = 2;
    } else if (result.classification[imax].label == "cat_Sick") {
        statusEsp32 = 3;
    } else {
        statusEsp32 = 4;
    }

    return statusEsp32;
}