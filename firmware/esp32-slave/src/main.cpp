
#include <Arduino.h>
#include "pins.h"      // pin tanımlamalarının kütüphanesi
#include <SPI.h>       // spi iletişimi kütüphanesi
#include "sx1278_register.h"


//! --- FUNCTIONS ---

uint8_t readRegister(int csPin, uint8_t address)  // burada adress fonksiyonu çağırdığızda read Register(0x42) dediğinde mesela address = 0x42 olacak 
{
    digitalWrite(csPin, LOW);
    SPI.transfer(address & 0x7F);  // adres ile 0x7F i and yaparak okuma/yazma bitini 0 yaparak okuma moduna kesin girmesini sağlıyoruz
    delay(10);
    uint8_t value = SPI.transfer(0x00);  // dönen değeri value ye atıyoruz elde tutmamız gerek döndüreceğiz sonrasında dışarı cünkü
    digitalWrite (csPin, HIGH);  // iletişimi bitiriyoruz ra01 e artık beni dinleme benle iletişimi bitir diyoruz
    return value;  // value değerini fonksiyonun dışına değer olarak döndürür cünkü biz fonk u çağırında bir değer döndürmemiz gerek karşılığında
}


void writeRegister(int csPin ,uint8_t address, uint8_t value)  // üstteki address ile bu aynı olmuyor merak etme
{

    digitalWrite(csPin, LOW);
    SPI.transfer(address | 0x80);  //* address ile 0x80 i bitsel or yapar böylece 0x8? i oluşturur ve o adreste yazma yapılabilir modu açar
    SPI.transfer(value);
    digitalWrite(csPin,HIGH);
}

void setLoraMode (int csPin)
{
    writeRegister(csPin, REG_OP_MODE, MODE_FSK_STANDBY);  //! slave i FSK/OOK seçimi ile standby moduna sokuyoruz. reset sonrası zaten bu halde ama ne olur ne olmaz + lf seçimi 1
    writeRegister(csPin, REG_OP_MODE, MODE_FSK_SLEEP);  //! slave i standby dan sleep e çekiyoruz fsk/ook hala aynı. fsk dan lora ya geçmek için önce sleep e çekmemiz lazım + lf 1
    writeRegister(csPin, REG_OP_MODE, MODE_LORA_SLEEP); //! slave i fsk + sleep den LoRa + sleep moduna çekiyoruz + lf seçimi 1
    writeRegister(csPin, REG_OP_MODE, MODE_LORA_STANDBY); //! LoRa + sleep den LoRa + standby moduna geçiyoruz. bu işlemin kısası yok + lf seçimi 1 (lf i hep eklemen lazım yoksa silinir)
}

void setLoraFreq (int csPin, int freq)
{

    constexpr uint32_t fxosc = 32;  // çip kristal osilatör frekansı. (MHz)

    if (freq >= 0 && freq <= 525)
    {
    uint32_t frf = (freq * 1UL << 19 )/(fxosc);  // 1UL << 19  2^19 yazmanın doğru hali cpp de ^ xor yerine kullanılıyor

    uint8_t msb = frf >> 16;  // frf nin 16 bit sağa kaydırılması yani en soldaki msb olan 8 bitinin kalması anlamına gelir 
    //* (frf 32 bitti yaptığımız işlemden sonra 16 bit kalır ama bizim değişkenimiz 8 bitlik olduğu için en sağdaki 8 biti alıyoruz 32 den 8 e geçişte kural budur)
    uint8_t mid = frf >> 8;   //  8 sağa kaydırdık lsb gitti mid ve msb kaldı 32 den 8 e geçiş olduğu için de mid 8 i aldı
    uint8_t lsb = frf;


    writeRegister(csPin,REG_FRF_MSB,msb);
    writeRegister(csPin,REG_FRF_MID,mid);
    writeRegister(csPin,REG_FRF_LSB,lsb);
    
    }

    else
    {
        Serial.println("Wrong frequency choice. Pls choose between 0 and 525 MHz");
    }

}


//! --- FUNCTIONS --- 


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

    //! --- PIN INPUT OUTPUTLARI AYARLAMASI ---

    digitalWrite(SLAVE1_RST, LOW); // slave i resetledik
    delay(10);
    digitalWrite(SLAVE1_RST, HIGH); // reseti durdurduk
    delay(10);

    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0)); //? SPI haberleşme ayarları: 1 MHz saat hızı, MSB öncelikli bit sırası ve SPI Mod 0.
    delay(10);

    uint8_t version = readRegister(SLAVE1_CS, 0x42);  // 0x42 registerini okur geriye registerin değerini döndürür ve version değişkeninin içine atar
    Serial.print("SX1278 Version: 0x");
    Serial.println(version, HEX);

    delay(10);

    bool LoraDetected = false;

    if (version == 0x12)
    {
        LoraDetected = true;
        Serial.println("Cihaz bulundu");
    }
    else
    {
        LoraDetected = false;
    }

    //* bool LoraDetected = (version == 0x12); yazmak da hemen hemen aynı işi görür



/*
    alttaki fonksiyon çağırımının açık ve manuel hali
    ! Her seferinde low high yapmak zorundayız yoksa ilkini 0x01 e sonrakileri 0x02 0x03 e falan yazıyor
    digitalWrite(SLAVE1_CS, LOW); // slave e beni dinlemeye başla dedik
    SPI.transfer(0x81);           // slave in 0000 0001 adresli regine yazma yapacağım infosu. 
    SPI.transfer(0x01);           // 
    digitalWrite(SLAVE1_CS, HIGH);
*/


//* 0x01, 3 farklı ayar yapılan alandır. fsk/ook ile lora arasında geçiş, standby sleep, hf lf registerlerine erişim. bu registerler high ve low frekans için ekstra ayarları tutar

    setLoraMode(SLAVE1_CS); // fonksiyon olarak yukarda tanımladık. fsk/ook standby -> fsk sleep -> lora sleep -> lora standby ı yapıyor biz hangi lora diye seçiyoruz


    uint8_t opMode =  readRegister(SLAVE1_CS,REG_OP_MODE);
    Serial.println(opMode , HEX);  //* burada registerların doğruluğuna dair çıktı alıyoruz

    // simdi modülün çalışma frekansını belirlememiz lazım. Bunun formülü F_Step = F_XOSC/2^19 şeklinde önce registerdeki her bir artışın kaç hz arttırdığını buluyoruz. F_STEP ile
    // ardından F_Hedef = 433 000 000 Hz ve F_Step = 61.03515625 Hz, FRF = F_Hedef / F_Step ile bulunur ve sonuç 7 094 272
    // bu değeri biz 3 adet 8 lik registere bölüyoruz. 0x06 0x07 0x08. Yazacağımız değerin hexadecimal karşılığı 0x6C4000 = 433 MHz

    // 433 MHz yi seçtiğimiz 3lü kısım 3 lü olma sebebi seçim kısmının 24 bit olması 8*3 şeklinde yazılıyor
/*
    writeRegister(SLAVE1_CS,REG_FRF_MSB,0x6C);
    writeRegister(SLAVE1_CS,REG_FRF_MID,0x40);
    writeRegister(SLAVE1_CS,REG_FRF_LSB,0x00);
*/

    setLoraFreq(SLAVE1_CS,433);  // yukardakinin fonksiyon hali, 433 MHz

    readRegister(SLAVE1_CS,REG_FRF_MSB);
    readRegister(SLAVE1_CS,REG_FRF_MID);
    readRegister(SLAVE1_CS,REG_FRF_LSB);




    SPI.endTransaction(); // node a spi ile işimiz bitti spi i kapatabiliriz artık dedik
}

void loop()
{
}
