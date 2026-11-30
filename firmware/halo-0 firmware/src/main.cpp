#include <Arduino.h>
#include <Wire.h>
#include <VL53L0X.h>
#include <Servo.h>



// Led Status Pin
const int led_pin = 25;

// Driver 1 pins
const int D1_PWMA = 0;
const int D1_PWMB = 1;
const int D1_AIN1 = 4;
const int D1_AIN2 = 5;
const int D1_BIN1 = 6;
const int D1_BIN2 = 7;

// Driver 2 pins
const int D2_PWMA = 2;
const int D2_PWMB = 3;
const int D2_AIN1 = 8;
const int D2_AIN2 = 9;
const int D2_BIN1 = 10;
const int D2_BIN2 = 11;

// Shared driver stby
const int STBY = 12;

// Encoder Pins
const int ENC_FL = 13;
const int ENC_BL = 14;
const int ENC_FR = 15;
const int ENC_BR = 16;

// SDA and SCL
const int TOF_SDA = 18;
const int TOF_SCL = 19;

// Servo
const int SERVO_PWM = 22;

// Battery divisor mesure
const int BATTERY_PIN = 26;
const float BATTERY_R_TOP = 100000.0;
const float BATTERY_R_BOTTOM = 47000.0;

//SDA SCL
arduino::MbedI2C tofWire(TOF_SDA, TOF_SCL);
VL53L0X tof;
bool tofReady = false;

// lost control
unsigned long lastOrder = 0;
unsigned long interval = 1000;
bool isActive = false;


// Memory
String memory = "";
bool memoryFull = false;

// State of motors
enum class State { Stopped, CW, CCW};

// State of groupped motors
State leftState = State::Stopped;
State rightState = State::Stopped;
State leftPendingState = State::Stopped;
State rightPendingState = State::Stopped;


// Transition for motor groups
bool leftTransitionActive = false;
bool rightTransitionActive = false;
unsigned long leftTransitionStart = 0;
unsigned long rightTransitionStart = 0;
unsigned long timer = 200;


// UART
arduino::UART KillaUART(20, 21);

// Servo
Servo servoRod;
const int BED_REST = 90;
const int BED_DUMP = 135;

// Encoder pulse counter
volatile unsigned long pulsesFL = 0;
volatile unsigned long pulsesBL = 0;
volatile unsigned long pulsesFR = 0;
volatile unsigned long pulsesBR = 0;


void countFL() {
    pulsesFL++;
}
void countBL() {
    pulsesBL++;
}
void countFR() {
    pulsesFR++;
}
void countBR() {
    pulsesBR++;
}


// initial pins and digital write
void setup() {
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, LOW);
  Serial.begin(115200);
  KillaUART.begin(115200);

  pinMode(led_pin, OUTPUT);
  pinMode(D1_PWMA, OUTPUT);
  pinMode(D1_PWMB, OUTPUT);
  pinMode(D1_AIN1, OUTPUT);
  pinMode(D1_AIN2, OUTPUT);
  pinMode(D1_BIN1, OUTPUT);
  pinMode(D1_BIN2, OUTPUT);
  pinMode(D2_PWMA, OUTPUT);
  pinMode(D2_PWMB, OUTPUT);
  pinMode(D2_AIN1, OUTPUT);
  pinMode(D2_AIN2, OUTPUT);
  pinMode(D2_BIN1, OUTPUT);
  pinMode(D2_BIN2, OUTPUT);
  pinMode(ENC_FL, INPUT);
  pinMode(ENC_BL, INPUT);
  pinMode(ENC_FR, INPUT);
  pinMode(ENC_BR, INPUT);
  digitalWrite(D1_AIN1, LOW);
  digitalWrite(D1_AIN2, LOW);
  digitalWrite(D1_BIN1, LOW);
  digitalWrite(D1_BIN2, LOW);
  digitalWrite(D2_AIN1, LOW);
  digitalWrite(D2_AIN2, LOW);
  digitalWrite(D2_BIN1, LOW);
  digitalWrite(D2_BIN2, LOW);
  digitalWrite(D1_PWMA, HIGH);
  digitalWrite(D1_PWMB, HIGH);
  digitalWrite(D2_PWMA, HIGH);
  digitalWrite(D2_PWMB, HIGH);

  attachInterrupt(digitalPinToInterrupt(ENC_FL), countFL, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_BL), countBL, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_FR), countFR, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_BR), countBR, RISING);

  tofWire.begin();
  tof.setBus(&tofWire);
  tof.setTimeout(100);
  tofReady = tof.init();

  servoRod.attach(SERVO_PWM);
  servoRod.write(BED_REST);

  analogReadResolution(12);
}


// Stop motors
void stopMotors() {
    Serial.println("stop solicitated");
    isActive = false;



    leftTransitionActive = false;
    rightTransitionActive = false;
    leftPendingState = State::Stopped;
    rightPendingState = State::Stopped;


    digitalWrite(D1_AIN1, LOW);
    digitalWrite(D1_AIN2, LOW);
    digitalWrite(D1_BIN1, LOW);
    digitalWrite(D1_BIN2, LOW);
    digitalWrite(D2_AIN1, LOW);
    digitalWrite(D2_AIN2, LOW);
    digitalWrite(D2_BIN1, LOW);
    digitalWrite(D2_BIN2, LOW);
    digitalWrite(D1_PWMA, HIGH);
    digitalWrite(D1_PWMB, HIGH);
    digitalWrite(D2_PWMA, HIGH);
    digitalWrite(D2_PWMB, HIGH);

    digitalWrite(STBY, HIGH);    
    
    leftState = State::Stopped;
    rightState = State::Stopped;


}
// Individual CW and CCW
void CW(int pwmValue, int in1Pin, int in2Pin, int PWM) {

    digitalWrite(in1Pin, HIGH);
    digitalWrite(in2Pin, LOW);
    analogWrite(PWM, pwmValue);
    digitalWrite(STBY, HIGH);

}
void CCW(int pwmValue, int in1Pin, int in2Pin, int PWM) {
    digitalWrite(in1Pin, LOW);
    digitalWrite(in2Pin, HIGH);
    analogWrite(PWM, pwmValue);
    digitalWrite(STBY, HIGH);


}
// Grouped motors
void leftCW(int pwmValue) {
    CW(pwmValue, D1_AIN1, D1_AIN2, D1_PWMA);
    CW(pwmValue, D1_BIN1, D1_BIN2, D1_PWMB);
    leftState = State::CW;
}
void leftCCW(int pwmValue){
    CCW(pwmValue, D1_AIN1, D1_AIN2, D1_PWMA);
    CCW(pwmValue, D1_BIN1, D1_BIN2, D1_PWMB);
    leftState = State::CCW;
}
void rightCW(int pwmValue) {
    CW(pwmValue, D2_AIN1, D2_AIN2, D2_PWMA);
    CW(pwmValue, D2_BIN1, D2_BIN2, D2_PWMB);
    rightState = State::CW;
}
void rightCCW(int pwmValue) {
    CCW(pwmValue, D2_AIN1, D2_AIN2, D2_PWMA);
    CCW(pwmValue, D2_BIN1, D2_BIN2, D2_PWMB);
    rightState = State::CCW;
}
void stopLeft() {
    leftPendingState = State::Stopped;
    leftTransitionActive = false;

    digitalWrite(D1_AIN1, LOW);
    digitalWrite(D1_AIN2, LOW);
    digitalWrite(D1_BIN1, LOW);
    digitalWrite(D1_BIN2, LOW);

    digitalWrite(D1_PWMA, HIGH);
    digitalWrite(D1_PWMB, HIGH);

    leftState = State::Stopped;
}
void stopRight() {
    rightPendingState = State::Stopped;
    rightTransitionActive = false;
    
    digitalWrite(D2_AIN1, LOW);
    digitalWrite(D2_AIN2, LOW);
    digitalWrite(D2_BIN1, LOW);
    digitalWrite(D2_BIN2, LOW);

    digitalWrite(D2_PWMA, HIGH);
    digitalWrite(D2_PWMB, HIGH);

    rightState = State::Stopped;


}


// Encoder count send
void sendEncoders() {
    noInterrupts();
    unsigned long fl = pulsesFL;
    unsigned long bl = pulsesBL;
    unsigned long fr = pulsesFR;
    unsigned long br = pulsesBR;
    interrupts();
    KillaUART.print("ENC ");
    KillaUART.print(fl);
    KillaUART.print(",");
    KillaUART.print(bl);
    KillaUART.print(",");
    KillaUART.print(fr);
    KillaUART.print(",");
    KillaUART.println(br);
}

// laser distance
void sendDistance() {

    unsigned int distanceMM = 0;
    if (tofReady == false) {
        KillaUART.println("DIST error INIT");
        return;
    } else {
        distanceMM = tof.readRangeSingleMillimeters();
        if (tof.timeoutOccurred() == false) {
            KillaUART.print("DIST ");
            KillaUART.println(distanceMM);
        } else {
            KillaUART.println("DIST error TIMEOUT");
        }

        
    }
}


// Servo
void dumpBed() {
    servoRod.write(BED_DUMP);
    KillaUART.println("Dump Requested");
}
void restBed() {
    servoRod.write(BED_REST);
    KillaUART.println("Rest Requested");
}

// Battery
void sendBattery() {
    int raw = analogRead(BATTERY_PIN);

    float adcVoltage = raw * 3.3/4095.0;
    float battVoltage = adcVoltage * (BATTERY_R_TOP + BATTERY_R_BOTTOM) / BATTERY_R_BOTTOM;

    KillaUART.print("BAT ");
    KillaUART.println(battVoltage);
    
}

void loop() {
    unsigned long currentOrderTime = millis();
    if (currentOrderTime - lastOrder >= interval && (isActive || leftTransitionActive || rightTransitionActive)  == true) {
        stopMotors();
        Serial.println("Singal Lost");
        
    }
    
    if (currentOrderTime - leftTransitionStart >= timer && leftTransitionActive == true) {
        leftTransitionActive = false;
        if (leftPendingState == State::CW) {
            leftCW(128);
            isActive = true;
        } else if (leftPendingState == State::CCW) {
            leftCCW(128);
            isActive = true;
        }
    }
    
    if (currentOrderTime - rightTransitionStart >= timer && rightTransitionActive == true) {
        rightTransitionActive = false;
        if (rightPendingState == State::CW) {
            rightCW(128);
            isActive = true;
        } else if (rightPendingState == State::CCW) {
            rightCCW(128);
            isActive = true;
        }
    }    

    if (KillaUART.available() > 0) {
        char received = KillaUART.read();
        if (received == '\r') {
            return;
        }
        else if (received == '\n') {

            if (memoryFull == false) {
                if (memory == "PING") {
                    Serial.println("PING DETECTED");
                    KillaUART.println("PONG");
                }

                if (memory == "ENC") {
                    sendEncoders();
                }

                if (memory == "DIST") {
                    sendDistance();
                }

                if (memory == "STOP") {
                    stopMotors();

                }

                if (memory == "DUMP") {
                    dumpBed();
                }

                if (memory == "REST") {
                    restBed();
                }
                
                if (memory == "BAT") {
                    sendBattery();
                }

                // CW CCW, right and left turns
                if (memory == "CCW" || memory == "LEFT") {
                    if (leftTransitionActive == true) {
                        leftPendingState = State::CCW;
                        lastOrder = currentOrderTime;
                    }
                    else if (leftState == State::CW) {
                        Serial.println("AL OTRO LADO!!!");
                        stopLeft();
                        leftPendingState = State::CCW;
                        leftTransitionStart = currentOrderTime;
                        leftTransitionActive = true;
                        lastOrder = currentOrderTime;
                    }
                    else {
                        Serial.println("CCW TURNNNN");
                        leftCCW(128);
                        lastOrder = currentOrderTime;
                        isActive = true;    
                    }                      
                }

                if (memory == "CW" || memory == "LEFT") {    
                    if (rightTransitionActive == true) {
                        rightPendingState = State::CW;
                        lastOrder = currentOrderTime;
                    }
                    else if (rightState == State::CCW) {
                        Serial.println("AL OTRO LADO!!!");
                        stopRight();
                        rightPendingState = State::CW;
                        rightTransitionStart = currentOrderTime;
                        rightTransitionActive = true;
                        lastOrder = currentOrderTime;
                    }
                    else {
                        Serial.println("CW TUUUUUURN");
                        rightCW(128);
                        lastOrder = currentOrderTime;
                        isActive = true;
                    }
                }

                if (memory == "CCW" || memory == "RIGHT") {
                    if (rightTransitionActive == true) {
                        rightPendingState = State::CCW;
                        lastOrder = currentOrderTime;
                    }
                    else if (rightState == State::CW) {
                        Serial.println("AL OTRO LADO!!!");
                        stopRight();
                        rightPendingState = State::CCW;
                        rightTransitionStart = currentOrderTime;
                        rightTransitionActive = true;
                        lastOrder = currentOrderTime;
                    }
                    else {
                        Serial.println("CCW TURNNNN");
                        rightCCW(128);
                        lastOrder = currentOrderTime;
                        isActive = true;    
                    }
                }
                
                if (memory == "CW" || memory == "RIGHT") {
                    if (leftTransitionActive == true) {
                        leftPendingState = State::CW;
                        lastOrder = currentOrderTime;
                    }
                    else if (leftState == State::CCW) {
                        Serial.println("AL OTRO LADO!!!");
                        stopLeft();
                        leftPendingState = State::CW;
                        leftTransitionStart = currentOrderTime;
                        leftTransitionActive = true;
                        lastOrder = currentOrderTime;
                    }
                    else {
                        Serial.println("CW TUUUUUURN");
                        leftCW(128);
                        lastOrder = currentOrderTime;
                        isActive = true;
                    }
                }   
                
            }
            memory = "";
            memoryFull = false;
        }
        else {
            if (memory.length() >= 32) {
                memoryFull = true;
            }
            else {
                memory += (received);
            }
        }
    }
}   