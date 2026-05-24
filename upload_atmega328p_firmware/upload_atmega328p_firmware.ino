#include <SPI.h>

#define VCC_PIN 49
#define MISO_PIN MISO
#define MOSI_PIN MOSI
#define SCK_PIN SCK
#define RESET_PIN SS

static_assert(MISO_PIN == 50);

byte flash_data[] = {
    0b00001000,0b11100100,
    0b11000001,0b00000000,0b00000000,0b10010010,
    0b00000110,0b11100000,
    0b11000010,0b00000000,0b00000000,0b10010010,
    0b00001011,0b11100001,
    0b11000100,0b00000000,0b00000000,0b10010010,
    0b00000000,0b11100000,
    0b11000101,0b00000000,0b00000000,0b10010010,
    0b00000000,0b11100011,
    0b11000000,0b00000000,0b00010000,0b10010000,
    0b00010101,0b11111100,
    0b11000110,0b00000000,0b00000000,0b10010010,
    0b11111010,0b11001111,
};

void setup() {
  Serial.begin(9600);
  delay(1000);

  Serial.println("begin program");
  pinMode(VCC_PIN, OUTPUT);
  pinMode(MISO_PIN, INPUT);
  pinMode(MOSI_PIN, OUTPUT);
  pinMode(SCK_PIN, OUTPUT);
  pinMode(RESET_PIN, OUTPUT);
  digitalWrite(VCC_PIN, LOW);
  digitalWrite(SCK_PIN, LOW);
  digitalWrite(RESET_PIN, LOW);
  digitalWrite(VCC_PIN, HIGH);
  SPI.begin();
  SPI.beginTransaction(SPISettings(10000, MSBFIRST, SPI_MODE0));

  digitalWrite(RESET_PIN, HIGH);
  delayMicroseconds(8);
  digitalWrite(RESET_PIN, LOW);

  delay(20);
  
  Serial.println("enable program");
  byte third_ret;
  do {
      SPI.transfer(0xac);
      SPI.transfer(0x53);
      third_ret = SPI.transfer(0x00);
      if (third_ret != 0x53) {
        Serial.println("do not sync!!!");
        Serial.print(third_ret);
        Serial.println(" is return");
      }
      SPI.transfer(0x00);

      digitalWrite(RESET_PIN, HIGH);
      delayMicroseconds(2);
      digitalWrite(RESET_PIN, LOW);
      delay(1000);
  } while (third_ret != 0x53);

  Serial.println("chip erase");
  SPI.transfer(0xac);
  SPI.transfer(0x80);
  SPI.transfer(0x00);
  SPI.transfer(0x00);
  delay(9);

  Serial.println("program flash");
  for (int i = 0; i < sizeof(flash_data)/sizeof(flash_data[0])/2; i++) {
    SPI.transfer(0x40);
    SPI.transfer(0x00);
    SPI.transfer(i);
    SPI.transfer(flash_data[i*2]);

    SPI.transfer(0x48);
    SPI.transfer(0x00);
    SPI.transfer(i);
    SPI.transfer(flash_data[i*2+1]);
  }
  SPI.transfer(0x4c);
  SPI.transfer(0x00);
  SPI.transfer(0x00);
  SPI.transfer(0x00);
  delay(5);

  Serial.println("verify flash");
  for (int i = 0; i < sizeof(flash_data)/sizeof(flash_data[0])/2; i++) {
    SPI.transfer(0x20);
    SPI.transfer(0);
    SPI.transfer(i);
    if (SPI.transfer(0) != flash_data[i*2]) {
      Serial.println("data verify fail");
    }

    SPI.transfer(0x28);
    SPI.transfer(0);
    SPI.transfer(i);
    if (SPI.transfer(0) != flash_data[i*2+1]) {
      Serial.println("data verify fail");
    }
  }
  Serial.println("program success");
  digitalWrite(VCC_PIN, LOW);
}

void loop() {
  delay(1000);
}
