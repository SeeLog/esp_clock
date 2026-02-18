#include <Arduino.h>

#define LED_1_PIN 32
#define LED_2_PIN 25

#define BUTTON_1_PIN 26
#define BUTTON_2_PIN 19

void setup()
{
  Serial.begin(115200);
  pinMode(LED_1_PIN, OUTPUT);
  pinMode(LED_2_PIN, OUTPUT);
  pinMode(BUTTON_1_PIN, INPUT_PULLUP);
  pinMode(BUTTON_2_PIN, INPUT_PULLUP);
  Serial.println("Start");
}

void loop()
{

}
