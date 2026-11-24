
#include <Arduino.h>
#include "pins.h"      // pin tanımlamalarının kütüphanesi
#include <SPI.h>       // spi iletişimi kütüphanesi


uint8_t readRegister(uint8_t address)  // burada adress fonksiyonu çağırdığızda readRegister(0x42) dediğinde mesela address = 0x42 olacak 
{
    digitalWrite(SLAVE1_CS, LOW);
    SPI.transfer(address);
    delay(10);
    uint8_t value = SPI.transfer(0x00);  // dönen değeri value ye atıyoruz elde tutmamız gerek döndüreceğiz sonrasında dışarı cünkü
    digitalWrite (SLAVE1_CS, HIGH);  // iletişimi bitiriyoruz ra01 e artık beni dinleme benle iletişimi bitir diyoruz
    return value;  // value değerini fonksiyonun dışına değer olarak döndürür cünkü biz fonk u çağırında bir değer döndürmemiz gerek karşılığında
}

void setup()
{

    Serial.begin(115200);                            // uart üzerinden espyi dinleyebilmek için serial A.K.A serial monitör
    SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI, SLAVE1_CS); // SPI ile lora ve espnin haberleşmesini sağlamak gerek bu komut spi donanım birimine pinleri yüklüyoruz. Veri aktarımı yok bu komutta

    //! --- PIN INPUT OUTPUTLARI AYARLAMASI ---

    pinMode(SLAVE1_CS, OUTPUT);
    digitalWrite(SLAVE1_CS, HIGH); // cs ile seçmek için pin i low yapmak lazım normalde ama bu pinin ilk açılışta high olması lazım ondan böyle kodlanıyor seçmek istediğimizde low a çekeceğiz

    pinMode(SLAVE1_RST, OUTPUT);
    digitalWrite(SLAVE1_RST, HIGH); // low olursa reset atıyor high iken reset yok normal çalışma durumu burada giriş mi çıkış mı pin ayarlayıp reseti kapattık

    pinMode(SLAVE1_DIO0, INPUT);
    digitalRead(SLAVE1_DIO0);

    //! --- ---

    digitalWrite(SLAVE1_RST, LOW); // slave i resetledik
    delay(10);
    digitalWrite(SLAVE1_RST, HIGH); // reseti durdurduk
    delay(10);

    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0)); //? SPI haberleşme ayarları: 1 MHz saat hızı, MSB öncelikli bit sırası ve SPI Mod 0.
    delay(10);

    uint8_t version = readRegister(0x42);  // 0x42 registerini okur geriye registerin değerini döndürür ve version değişkeninin içine atar
    Serial.print("SX1278 Version: 0x");
    Serial.println(version, HEX);

    delay(10);

    bool LoraDetected = false;

    if (version == 0x12)
    {
        LoraDetected = true;
    }
    else
    {
        LoraDetected = false;
    }

    //* bool LoraDetected = (version == 0x12); yazmak da hemen hemen aynı işi görür

    //! Her seferinde low high yapmak zorundayız yoksa ilkini 0x01 e sonrakileri 0x02 0x03 e falan yazıyor

    digitalWrite(SLAVE1_CS, LOW); // slave e beni dinlemeye başla dedik
    SPI.transfer(0x81);           // slave in 0000 0001 adresli regine yazma yapacağım infosu. 
    SPI.transfer(0x01);           // slave i FSK/OOK seçimi ile standby moduna sokuyoruz. reset sonrası zaten bu halde ama emniyet kemeri gibi düşün ne olur ne olmaz
    digitalWrite(SLAVE1_CS, HIGH);

    digitalWrite(SLAVE1_CS, LOW);
    SPI.transfer(0x81); // slave in 0000 0001 adresli regine yazma yapacağım infosu
    SPI.transfer(0x00); //! slave i standby dan sleep e çekiyoruz fsk/ook hala aynı. sfk dan lora ya geçmek için önce sleep e çekmemiz lazım
    digitalWrite(SLAVE1_CS, HIGH);

    digitalWrite(SLAVE1_CS, LOW);
    SPI.transfer(0x81); // slave in 0000 0001 adresli regine yazma yapacağım infosu
    SPI.transfer(0x80); // slave i fsk + sleep den LoRa + sleep moduna çekiyoruz
    digitalWrite(SLAVE1_CS, HIGH);

    digitalWrite(SLAVE1_CS, LOW);
    SPI.transfer(0x81); // slave in 0000 0001 adresli regine yazma yapacağım infosu
    SPI.transfer(0x81); // LoRa + sleep den LoRa + standby moduna geçiyoruz. bu işlemin kısası yok en fazla ilk adımı kesebilirsin ama sıralama ve yöntem hep bu
    digitalWrite(SLAVE1_CS, HIGH);

    // simdi modülün çalışma frekansını belirlememiz lazım. Bunun formülü F_Step = F_XOSC/2^19 şeklinde önce registerdeki her bir artışın kaç hz arttırdığını buluyoruz. F_STEP ile
    // ardından F_Hedef = 433 000 000 Hz ve F_Step = 61.03515625 Hz, FRF = F_Hedef / F_Step ile bulunur ve sonuç 7 094 272
    // bu değeri biz 3 adet 8 lik registere bölüyoruz. 0x06 0x07 0x08. Yazacağımız değerin hexadecimal karşılığı 0x6C4000

    digitalWrite(SLAVE1_CS, LOW);
    SPI.transfer(0x86); // Frekans verisinin ilk 8inin yazılacağı kısmıa ben sana yazı yazacağım diyoruz + adresi veriyoruz ve adres her yazımda 1 artıyor onu unutma
    SPI.transfer(0x6C);
    digitalWrite(SLAVE1_CS, HIGH);

    digitalWrite(SLAVE1_CS, LOW);
    SPI.transfer(0x87);
    SPI.transfer(0x40);
    digitalWrite(SLAVE1_CS, HIGH);

    digitalWrite(SLAVE1_CS, LOW);
    SPI.transfer(0x88);
    SPI.transfer(0x00);
    digitalWrite(SLAVE1_CS, HIGH);

    SPI.endTransaction(); // node a spi ile işimiz bitti spi i kapatabiliriz artık dedik
}

void loop()
{
}
