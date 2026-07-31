#include <Arduino.h>
#include "config.h"
#include "secrets.h"
#include "lora.h"
#include "buzzer.h"
#include <delays.h>

DELAYMS_T d3(1000);

static char recv_buf[512];
static bool is_exist = false;
static bool is_join = false;

static int at_send_check_response(const char *p_ack, int timeout_ms, const char *p_cmd, ...)
{
    int ch;
    
    int index = 0;
    int startMillis = 0;
    va_list args;
    memset(recv_buf, 0, sizeof(recv_buf)); // set recv_buf to zeros
    va_start(args, p_cmd);
    Serial2.printf(p_cmd, args); // send command to LoRa E5
    Serial.printf(p_cmd, args);
    va_end(args);
    delay(200);
    
    startMillis = millis();
 
    if (p_ack == NULL) {
        return 0;
    }
 
    do {
        while (Serial2.available() > 0) { // as long as LoRa module receives data
            ch = Serial2.read();          // read the data
            recv_buf[index++] = ch;       // store in recv_buf
            Serial.print((char)ch);       // display in Serial Monitor
            delay(2);
        }
 
        if (strstr(recv_buf, p_ack) != NULL) { // if p_ack is found in recv_buf, return 1
            return 1;
        }
 
    } while (millis() - startMillis < timeout_ms); // Read the response from LoRa E5 within the timeout_ms
    return 0;
}

static void recv_parse(char *p_msg)
{
    if (p_msg == NULL) {
        return;
    }
    char *p_start = NULL;
    
    int rssi = 0;
    int snr = 0;
    char data;

    p_start = strstr(p_msg, "RX");
    //downlink
    if(p_start && (1 == sscanf(p_start, "RX: \"%2x\"", &data))){
      Serial.printf("rx: %d\n", data);
      if(data == 0x01){ // cat_Happy
        digitalWrite(LEDG, LOW);
        digitalWrite(LEDR, HIGH);
        digitalWrite(LED, LOW);
      }
      else if(data == 0x02){ // cat_Distress
        digitalWrite(LEDR, LOW);
        digitalWrite(LEDG, HIGH);
        digitalWrite(LED, LOW);
        jigglyPuff();
      }
      else if(data == 0x03){ // cat_Sick
      if (d3.dlyExpiredRestart()) {
        // CHANGED: hardcoded pin 12 replaced with LED constant for consistency
        // digitalRead(12) works only because LED happens to be pin 12, but breaks if pin changes.
        // digitalWrite(LED, !digitalRead(12));
        digitalWrite(LED, !digitalRead(LED));
      }
      digitalWrite(LEDR, HIGH);
      digitalWrite(LEDG, HIGH);
      }
}
    
    p_start = strstr(p_msg, "RSSI"); // find "RSSI" in p_msg
    // if p_start is not NULL, capture the RSSI value as Finteger
    if (p_start && (1 == sscanf(p_start, "RSSI %d,", &rssi))) { 
        Serial.print("rssi: ");
        Serial.println(rssi);
    }

    p_start = strstr(p_msg, "SNR"); // find "SNR" in p_msg
    // if p_start is not NULL, capture the RSSI value as integer
    if (p_start && (1 == sscanf(p_start, "SNR %d", &snr))) {
        Serial.print("snr: ");
        Serial.println(snr);
    }

}

void lora_setup(){
    delay(5000); // let LoRa E5 start up before initializing it
    Serial2.begin(9600); // Setup communication with Lora-E5 module that is connected to UART2
    Serial.print("E5 LORAWAN TEST\r\n");
    if (at_send_check_response("+AT: OK", 100, "AT\r\n")){
        is_exist  = true;
        at_send_check_response("+ID: AppEui", 1000, "AT+ID\r\n");
        at_send_check_response("+MODE: LWOTAA", 1000, "AT+MODE=LWOTAA\r\n");
        
        // use the following 2 lines for EU868 band, ensure similar setting in TTN
        // For 2023 Apr semester, use only EU868 band
        at_send_check_response("+DR: EU868", 1000, "AT+DR=EU868\r\n");
        at_send_check_response("+CH: NUM", 1000, "AT+CH=NUM,0-2\r\n");
        
        // use the following 2 lines for AS923 band, ensure similar setting in TTN
        // Do not use this band for 2023 April semester
        // at_send_check_response("+DR: AS923", 1000, "AT+DR=AS923\r\n");
        // at_send_check_response("+CH: NUM", 1000, "AT+CH=NUM,0-1\r\n");
        
        at_send_check_response("+CH: NUM", 1000, "AT+CH=NUM,0-1\r\n");
        at_send_check_response("+KEY: APPKEY", 1000, "AT+KEY=APPKEY,\"" APPKEY "\"\r\n");
        at_send_check_response("+CLASS: C", 1000, "AT+CLASS=A\r\n");
        at_send_check_response("+PORT: 8", 1000, "AT+PORT=8\r\n");

        delay(200);
        Serial.println("LoRaWAN");
        is_join = true;
    }
    else {
        is_exist = false;
        Serial.print("No E5 module found.\r\n");
    }
}

void lora_send(int statusEsp32)
{
    if (is_exist) { // if LoRa device is found
        int ret = 0;
        if (is_join) { // true for once only after setup() to join network
            ret = at_send_check_response("+JOIN: Network joined", 12000, "AT+JOIN\r\n"); 
            if (ret) {
                is_join = false; // do not join network again in the next loop
            }
            else{
                at_send_check_response("+ID: AppEui", 1000, "AT+ID\r\n");
                Serial.print("JOIN failed!\r\n\r\n");
                delay(10000);
            }
        }
        else {  // after joining, start to transmit (and receive) data
            char cmd[128];
            // REMOVED: classification label comparisons were here but used `result` and `imax`
            // which belong to inference.cpp — they do not exist in this scope and would not compile.
            // The statusEsp32 value is now passed in as a parameter from run_inference().
            //
            // Old code:
            // if(result.classification[imax].label == "cat_Happy") { statusEsp32 = 1; }
            // else if(result.classification[imax].label == "cat_Distress") { statusEsp32 = 2; }
            // else if(result.classification[imax].label == "cat_Sick") { statusEsp32 = 3; }
            // else if(result.classification[imax].label == "Uncertain") { statusEsp32 = 4; }

            // combine sensor data with AT command to transmit
            // CHANGED: original had "%04X%04X%04X" (3 format specifiers) but only 1 argument,
            // which causes undefined behaviour — reading garbage from the stack.
            // sprintf(cmd, "AT+CMSGHEX=\"%04X%04X%04X\"\r\n", (int)statusEsp32);
            sprintf(cmd, "AT+CMSGHEX=\"%04X\"\r\n", (int)statusEsp32);
            ret = at_send_check_response("Done", 10000, cmd);
            if (ret){
                recv_parse(recv_buf); // interpret the response (including received data) after transmit is done
            }
            else {
                Serial.print("Send failed!\r\n\r\n");                
            }
            delay(20000); // LoRa is not meant to transmit data too often (Fair Use Policy)
        }
    }
    else {
        delay(1000); // if no LoRa device is found, read sensor data every 1 second
    }
}