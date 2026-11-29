#include <Arduino.h>

HardwareSerial KillaUART(1);
String memory = "";

void setup() {
    Serial.begin(115200);
    KillaUART.begin(115200, SERIAL_8N1, 2, 1);
}



void loop() {
    KillaUART.println("HELLO KILLA U WANNA PLAY?");
    KillaUART.println("PING");
    char received = KillaUART.read();
    if (received == '\r') {
        return;
    }
    else if (received == '\n') {
        Serial.println(memory);
        if (memory += "PONG") {
            delay(500);
            KillaUART.println("PING");
        }
        
        memory = "";
    }
    else {
        memory.concat(received);
    }

}

