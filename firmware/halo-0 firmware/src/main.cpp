#include <Arduino.h>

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


// lost control
unsigned long lastOrder = 0;
unsigned long interval = 1000;
bool isActive = false;


// Memory is full
bool memoryFull = false;



// State of motors
enum class State { Stopped, CW, CCW};
State currentState = State::Stopped;
State pendingState = State::Stopped;

// Transition
bool transitionActive = false;
unsigned long transitionStart = 0;
unsigned long timer = 200;


arduino::UART KillaUART(20, 21);
String memory = "";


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
}

void stopMotors() {
    Serial.println("stop solicitated");
    isActive = false;
    transitionActive = false;
    pendingState = State::Stopped;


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
    
    currentState = State::Stopped;


}

void CW(int pwmValue, int in1Pin, int in2Pin, int PWM) {

    digitalWrite(in1Pin, HIGH);
    digitalWrite(in2Pin, LOW);
    analogWrite(PWM, pwmValue);
    digitalWrite(STBY, HIGH);

    currentState = State::CW;
}

void CCW(int pwmValue, int in1Pin, int in2Pin, int PWM) {
    digitalWrite(in1Pin, LOW);
    digitalWrite(in2Pin, HIGH);
    analogWrite(PWM, pwmValue);
    digitalWrite(STBY, HIGH);

    currentState = State::CCW;
}

void loop() {

    unsigned long currentOrderTime = millis();
    if (currentOrderTime - lastOrder >= interval && (isActive || transitionActive)  == true) {
        stopMotors();
        Serial.println("Singal Lost");
        
    }
    
    if (currentOrderTime - transitionStart >= timer && transitionActive == true) {
        transitionActive = false;
        if (pendingState == State::CW) {
            CW(128, D1_AIN1, D1_AIN2, D1_PWMA);
            isActive = true;
        } else if (pendingState == State::CCW) {
            CCW(128, D1_AIN1, D1_AIN2, D1_PWMA);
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
                if (memory =="PING") {
                    Serial.println("PING DETECTED");
                    KillaUART.println("PONG");
                }
                if (memory == "STOP") {
                    stopMotors();

                }
                
                
                if (memory == "CW") {
                    if (transitionActive == true) {
                        pendingState = State::CW;
                        lastOrder = currentOrderTime;
                    }
                    else if (currentState == State::CCW) {
                        Serial.println("AL OTRO LADO!!!");
                        stopMotors();
                        pendingState = State::CW;
                        transitionStart = currentOrderTime;
                        transitionActive = true;
                        lastOrder = currentOrderTime;
                    }
                    else {
                        Serial.println("CW TUUUUUURN");
                        CW(128, D1_AIN1, D1_AIN2, D1_PWMA);
                        lastOrder = currentOrderTime;
                        isActive = true;
                    }
                }

                if (memory == "CCW") {
                    if (transitionActive == true) {
                        pendingState = State::CCW;
                        lastOrder = currentOrderTime;
                    }
                    else if (currentState == State::CW) {
                        Serial.println("AL OTRO LADO!!!");
                        stopMotors();
                        pendingState = State::CCW;
                        transitionStart = currentOrderTime;
                        transitionActive = true;
                        lastOrder = currentOrderTime;
                    }
                    else {
                        Serial.println("CCW TURNNNN");
                        CCW(128, D1_AIN1, D1_AIN2, D1_PWMA);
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