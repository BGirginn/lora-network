

#include "Arduino.h"
#include "esp32-hal-gpio.h"
#include "pins.h"

void setup () // burası bizim ön bilgi ve ayar kısmımız gibi düşünebilirsin işte monitör mode un frekansını falan ayarlıyoruz mesela
{
    Serial.begin(115200);
    Serial.println("slave başlatıldı");
}

void loop()
{
    Serial.print("calisiyor");

    pinMode(LORA_CS, OUTPUT);

}

