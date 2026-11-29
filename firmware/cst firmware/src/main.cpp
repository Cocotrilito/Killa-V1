#include <Arduino.h>

bool memoryFull = false;


unsigned long lastPing = 0;
const unsigned long PingInterval = 1000;


HardwareSerial KillaUART(1);
String memory = "";




void setup() {
    Serial.begin(115200);
    KillaUART.begin(115200, SERIAL_8N1, 2, 1);
}



void loop() {

    unsigned long currentTime = millis();

    if (currentTime - lastPing >= PingInterval) {
        KillaUART.println("PING");
        lastPing = currentTime;
    }

    
    
    if (KillaUART.available() > 0) {
        char received = KillaUART.read();
        if (received == '\r') {
            return;
        }
        else if (received == '\n') {
            if (memoryFull == false) {
                Serial.println(memory);
                if (memory == "PONG") {
                    Serial.println("Halo has responded");
                }
            }

            memory = "";
            memoryFull = false;
        }
        else {
            if (memory.length() >= 30) {
                memoryFull = true;
            } else {
                memory += (received);
            }
        }
    }

    
}

