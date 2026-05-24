/* First you should sure you have a 12V DC power.
 * Or you would not able to use parallel programming of atmega328p
 * +12V will be apllied to RESET pin of atmega328p in parallel proramming.
 * ----------------------------------------------------------------------
 * Method of entering programming mode:
 * 1. Set Prog_enable pins to "0000", RESET pin to 0V and Vcc to 0V.
 * 2. Apply 4.5 - 5.5V between Vcc and GND.
 * Ensure that Vcc reaches at least 1.8V within the next 20 us.
 * 1. Wait 20 - 60 us, and apply 11.5 - 12.5V to RESET.
 * 2. Keep the Prog_enable pins unchanged for at least 10us after the High-voltage has been applied to ensure
      the Prog_enable Signature has been latched.
 * 3. Wait at least 300 us before giving any parallel programming commands.
 * 4. Exit Programming mode by power the device down or by bringing RESET pin to 0V.
 * There is anothre method that I have not test. You could read datasheet to find that method.
*/
/*
 * According datasheet of atmega328p, these pins is defined.
 * These pins is in atmega328p and I/O is for atmega328p that
 * will be programmed.
 * Such as O means that programmer will receive signal from atmega328p
 *
 *                 Pin Name Mapping
 * ----------------------------------------------------------
 * Signal Name in     Pin Name        I/O            Function
   Programming Mode    
 * ----------------------------------------------------------
 * RDY or BSY pin     PD1             O              0: Device is busy programming
                                                     1: Device is ready for new command.
 * OE                 PD2             I              Output Enable(Active low)
 * WR                 PD3             I              Write Pulse(Active low)
 * BS1                PD4             I              Byte Select 1("0" selects Low byte, "1" selects High byte)
 * XA0                PD5             I              XTAL Action Bit 0
 * XA1                PD6             I              XTAL Action Bit 1
 * PAGEL              PD7             I              Program memory and EEPROM Data Page Load
 * BS2                PC2             I              Byte Select 2 ("0" selects Low byte, "1" selects 2'nd High byte)
 * DATA               {PC[1:0]:PB[5:0]} I/O          Bi-directional Data bus (Output when OE pin is low)
 * ----------------------------------------------------------
 *
*/

/*
 * These defines will connect programmer digital gpio pin to atmega328p pin.
 * So if you want use other pins in programmer, you should change these defines.
 * Such as "#define RDY_PIN 2" means you should connect D2 pin of programmer and RDY pin of atmega328p
 * Because of programmer should be arduino, so you could see pinout.pdf of your arduino device.
*/
#define RDY_PIN 2
#define BSY_PIN RDY_PIN
#define OE_PIN 3
#define WR_PIN 4
#define BS1_PIN 5
#define XA0_PIN 6
#define XA1_PIN 7
#define PAGEL_PIN 8
#define BS2_PIN 9

#define XTAL1_PIN 10

#define DATA0_PIN 22
#define DATA1_PIN 23
#define DATA2_PIN 24
#define DATA3_PIN 25
#define DATA4_PIN 26
#define DATA5_PIN 27
#define DATA6_PIN 28
#define DATA7_PIN 29

#define RESET_PIN 11
#define VCC_PIN 12
#define AVCC_PIN 13

/* These Prog_enable pins is for entering programming mode
 */
#define Prog_enable_0 BS1_PIN
#define Prog_enable_1 XA0_PIN
#define Prog_enable_2 XA1_PIN
#define Prog_enable_3 PAGEL_PIN

/* This is for monitoring voltage of Vcc, but may be not used.
*/
#define VCC_MONITOR_PIN A0

#include "command.h"
#include "target.h"

void set_data_pin_mode(int mode) {
  pinMode(DATA0_PIN, mode);
  pinMode(DATA1_PIN, mode);
  pinMode(DATA2_PIN, mode);
  pinMode(DATA3_PIN, mode);
  pinMode(DATA4_PIN, mode);
  pinMode(DATA5_PIN, mode);
  pinMode(DATA6_PIN, mode);
  pinMode(DATA7_PIN, mode);
}

void init_programmer() {
  pinMode(VCC_PIN, OUTPUT);
  pinMode(AVCC_PIN, OUTPUT);
  pinMode(RESET_PIN, OUTPUT);
  pinMode(XTAL1_PIN, OUTPUT);

  pinMode(RDY_PIN, INPUT);
  pinMode(OE_PIN, OUTPUT);
  pinMode(WR_PIN, OUTPUT);
  pinMode(BS1_PIN, OUTPUT);
  pinMode(XA0_PIN, OUTPUT);
  pinMode(XA1_PIN, OUTPUT);
  pinMode(PAGEL_PIN, OUTPUT);
  pinMode(BS2_PIN, OUTPUT);
  
  set_data_pin_mode(OUTPUT);

  digitalWrite(XTAL1_PIN, LOW);
  digitalWrite(OE_PIN, HIGH);
  digitalWrite(WR_PIN, HIGH);
  digitalWrite(PAGEL_PIN, LOW);
  digitalWrite(BS2_PIN, LOW);
}

int enter_programming_mode_method_0() {
  digitalWrite(Prog_enable_0, LOW);
  digitalWrite(Prog_enable_1, LOW);
  digitalWrite(Prog_enable_2, LOW);
  digitalWrite(Prog_enable_3, LOW);

  digitalWrite(RESET_PIN, LOW);
  digitalWrite(VCC_PIN, LOW);
  digitalWrite(AVCC_PIN, LOW);

  digitalWrite(VCC_PIN, HIGH);
  digitalWrite(AVCC_PIN, HIGH);
  
  delayMicroseconds(20);
  int vcc_value = analogRead(VCC_MONITOR_PIN);
  if (vcc_value < 360) {
    return -1;
  }
  digitalWrite(RESET_PIN, HIGH);

  delayMicroseconds(10);

  delayMicroseconds(300);
  return 0;
}

int enter_programming_mode_method_1() {
  digitalWrite(Prog_enable_0, LOW);
  digitalWrite(Prog_enable_1, LOW);
  digitalWrite(Prog_enable_2, LOW);
  digitalWrite(Prog_enable_3, LOW);

  digitalWrite(RESET_PIN, LOW);
  digitalWrite(VCC_PIN, LOW);
  digitalWrite(AVCC_PIN, LOW);

  delay(1);
  
  digitalWrite(VCC_PIN, HIGH);
  digitalWrite(AVCC_PIN, HIGH);
  
  for (int i = 0; i < 1024*10; i++) {
    int vcc_value = analogRead(VCC_MONITOR_PIN);
    if (vcc_value > (int)(0.9 * 1024/5)) {
      break;
    }
  }
  int vcc_value = analogRead(VCC_MONITOR_PIN);
  if ( vcc_value < (int)(0.9 * 1024/5) || vcc_value > (int)(1.1*1024/5) ) {
    return -1;
  }

  delayMicroseconds(10);

  for (int i = 0; i < 1024*10; i++) {
    vcc_value = analogRead(VCC_MONITOR_PIN);
    if (vcc_value > (int)(4.5 * 1024/5)) {
      break;
    }
  }
  vcc_value = analogRead(VCC_MONITOR_PIN);
  if ( vcc_value < (int)(4.5 * 1024/5)) {
    return -1;
  }
  return 0;
}

void exit_programming_mode_method_0() {
  digitalWrite(VCC_PIN, LOW);
  digitalWrite(AVCC_PIN, LOW);

  delay(100);
  digitalWrite(RESET_PIN, LOW);
}

void exit_programming_mode_method_1() {
  digitalWrite(RESET_PIN, LOW);
}

void set_data_byte(byte b) {
  digitalWrite(DATA0_PIN, bitRead(b, 0));
  digitalWrite(DATA1_PIN, bitRead(b, 1));
  digitalWrite(DATA2_PIN, bitRead(b, 2));
  digitalWrite(DATA3_PIN, bitRead(b, 3));
  digitalWrite(DATA4_PIN, bitRead(b, 4));
  digitalWrite(DATA5_PIN, bitRead(b, 5));
  digitalWrite(DATA6_PIN, bitRead(b, 6));
  digitalWrite(DATA7_PIN, bitRead(b, 7));
}

byte read_data_byte() {
  byte res;
  bitWrite(res, 0, digitalRead(DATA0_PIN));
  bitWrite(res, 1, digitalRead(DATA1_PIN));
  bitWrite(res, 2, digitalRead(DATA2_PIN));
  bitWrite(res, 3, digitalRead(DATA3_PIN));
  bitWrite(res, 4, digitalRead(DATA4_PIN));
  bitWrite(res, 5, digitalRead(DATA5_PIN));
  bitWrite(res, 6, digitalRead(DATA6_PIN));
  bitWrite(res, 7, digitalRead(DATA7_PIN));
  return res;
}

void give_xtal1_positive_pulse() {
  digitalWrite(XTAL1_PIN, HIGH);
  //delayMicroseconds(1);
  digitalWrite(XTAL1_PIN, LOW);
}

void give_wr_negative_pulse() {
  digitalWrite(WR_PIN, LOW);
  //delayMicroseconds(1);
  digitalWrite(WR_PIN, HIGH);
}

void give_pagel_positive_pulse() {
  digitalWrite(PAGEL_PIN, HIGH);
  //delayMicroseconds(1);
  digitalWrite(PAGEL_PIN, LOW);
}

void wait_for_rdy() {
  int ready;
  for (int i = 0; i < 1000; i++) {
    ready = digitalRead(RDY_PIN);
    if (ready == HIGH) {
      break;
    }
  }
  
  if (ready == LOW) {
  }
}

void load_command(byte cmd) {
  digitalWrite(XA1_PIN, HIGH);
  digitalWrite(XA0_PIN, LOW);
  
  digitalWrite(BS1_PIN, LOW);

  set_data_byte(cmd);

  // This should wait for data if cpu frequence is high.
  //delayMicroseconds(1);

  give_xtal1_positive_pulse();
}

void load_address_high_byte(byte addr) {
  digitalWrite(XA1_PIN, LOW);
  digitalWrite(XA0_PIN, LOW);
  
  digitalWrite(BS1_PIN, HIGH);
  
  set_data_byte(addr);

  // This should wait for data if cpu frequence is high.
  //delayMicroseconds(1);

  give_xtal1_positive_pulse();
}

void load_address_low_byte(byte addr) {
  digitalWrite(XA1_PIN, LOW);
  digitalWrite(XA0_PIN, LOW);

  digitalWrite(BS1_PIN, LOW);
  
  set_data_byte(addr);

  // This should wait for data if cpu frequence is high.
  //delayMicroseconds(1);

  give_xtal1_positive_pulse();
}

void load_data_low_byte(byte data) {
  digitalWrite(XA1_PIN, LOW);
  digitalWrite(XA0_PIN, HIGH);
  
  digitalWrite(BS1_PIN, LOW);
  
  set_data_byte(data);
  
  give_xtal1_positive_pulse();
}

void load_data_high_byte(byte data) {
  digitalWrite(XA1_PIN, LOW);
  digitalWrite(XA0_PIN, HIGH);
  
  digitalWrite(BS1_PIN, HIGH);
  
  set_data_byte(data);
  
  give_xtal1_positive_pulse();
}

void latch_data() {
  give_pagel_positive_pulse();
}


void give_wr_negative_pulse_and_wait_for_rdy() {
  give_wr_negative_pulse();
  wait_for_rdy();
}

void program_page() {
  give_wr_negative_pulse_and_wait_for_rdy();
}

void end_page_programming() {
  load_command(0b00000000);
  give_xtal1_positive_pulse();
}

void chip_erase() {
  load_command(0b10000000);
  give_wr_negative_pulse_and_wait_for_rdy();
}

void programming_flash_word(uint16_t address, uint16_t word) {
  load_command(0b00010000);
  load_address_low_byte(lowByte(address));
  load_data_low_byte(lowByte(word));
  load_data_high_byte(highByte(word));
  latch_data();
  load_address_high_byte(highByte(address));
  program_page();
  end_page_programming();
}

void programming_flash_page(uint16_t page_address, uint16_t (*page_data_fun)()) {
  load_command(0b00010000);
  for (int i = 0; i < FLASH_PAGE_SIZE; i++) {
    uint16_t addr = page_address + i;
    uint16_t data = page_data_fun();
    load_address_low_byte(lowByte(addr));
    load_data_low_byte(lowByte(data));
    load_data_high_byte(highByte(data));
    latch_data();
  }
  load_address_high_byte(highByte(page_address));
  program_page();
  end_page_programming();
}

void programming_eeprom_byte(uint16_t address, byte data) {
  load_command(0b00010001);
  load_address_high_byte(highByte(address));
  load_address_low_byte(lowByte(address));
  load_data_low_byte(data);
  latch_data();
  program_page();
}

void programming_eeprom_page(uint16_t address, byte (*data_fun)()) {
  load_command(0b00010001);
  load_address_high_byte(highByte(address));
  
  for (int i = 0; i < EEPROM_PAGE_SIZE; i++) {
    load_address_low_byte(i);
    load_data_low_byte(data_fun());
    latch_data();
  }
  
  program_page();
}

uint16_t reading_flash_word(uint16_t address) {
  load_command(0b00000010);
  load_address_high_byte(highByte(address));
  load_address_low_byte(lowByte(address));
  
  set_data_pin_mode(INPUT);
  digitalWrite(OE_PIN, LOW);

  digitalWrite(BS1_PIN, LOW);
  byte low_byte = read_data_byte();
  
  digitalWrite(BS1_PIN, HIGH);
  byte high_byte = read_data_byte();

  digitalWrite(OE_PIN, HIGH);
  set_data_pin_mode(OUTPUT); 
  
  return (high_byte << 8) | low_byte;
}

void reading_flash_page(uint16_t addr, void (*data_fun)(uint16_t)) {
  load_command(0b00000010);
  load_address_high_byte(highByte(addr));

  for (int i = 0; i < FLASH_PAGE_SIZE; i++) {
    load_address_low_byte(i);
    
    set_data_pin_mode(INPUT);
    digitalWrite(OE_PIN, LOW);
    
    digitalWrite(BS1_PIN, LOW);
    byte low_byte = read_data_byte();
    digitalWrite(BS1_PIN, HIGH);
    byte high_byte = read_data_byte();

    digitalWrite(OE_PIN, HIGH);
    set_data_pin_mode(OUTPUT);
    
    uint16_t flash_word = (high_byte << 8) | low_byte;
    data_fun(flash_word);
  }
}

byte reading_eeprom_byte(uint16_t address) {
  load_command(0b00000011);
  load_address_high_byte(highByte(address));
  load_address_low_byte(lowByte(address));

  digitalWrite(BS1_PIN, LOW);
  
  set_data_pin_mode(INPUT);
  digitalWrite(OE_PIN, LOW);
  byte eeprom_byte = read_data_byte();
  digitalWrite(OE_PIN, HIGH);
  set_data_pin_mode(OUTPUT);
  
  return eeprom_byte;
}

void reading_eeprom_page(uint16_t addr, void (*data_fun)(byte)) {
  load_command(0b00000011);
  load_address_high_byte(highByte(addr));

  digitalWrite(BS1_PIN, LOW);
  
  for (int i = 0; i < EEPROM_PAGE_SIZE; i++) {
    load_address_low_byte(i);
    
    set_data_pin_mode(INPUT);
    digitalWrite(OE_PIN, LOW);
    byte eeprom_byte = read_data_byte();
    digitalWrite(OE_PIN, HIGH);
    set_data_pin_mode(OUTPUT);

    data_fun(eeprom_byte);
  }
}

void programming_fuse_low_bits(byte fuse_low_bits) {
  load_command(0b01000000);
  load_data_low_byte(fuse_low_bits);
  digitalWrite(BS1_PIN, LOW);
  digitalWrite(BS2_PIN, LOW);
  give_wr_negative_pulse_and_wait_for_rdy();
}

void programming_fuse_high_bits(byte fuse_high_bits) {
  load_command(0b01000000);
  load_data_low_byte(fuse_high_bits);
  digitalWrite(BS1_PIN, HIGH);
  digitalWrite(BS2_PIN, LOW);
  give_wr_negative_pulse_and_wait_for_rdy();
}

void programming_fuse_ext_bits(byte fuse_ext_bits) {
  load_command(0b01000000);
  load_data_low_byte(fuse_ext_bits);
  digitalWrite(BS1_PIN, LOW);
  digitalWrite(BS2_PIN, HIGH);
  give_wr_negative_pulse_and_wait_for_rdy();
}

void programming_lock_bits(byte lock_bits) {
  load_command(0b00100000);
  load_data_low_byte(lock_bits);
  give_wr_negative_pulse_and_wait_for_rdy();
}

byte read_calibration_byte() {
  load_command(0b00001000);
  load_address_low_byte(0);
  
  digitalWrite(BS1_PIN, HIGH);

  set_data_pin_mode(INPUT);
  digitalWrite(OE_PIN, LOW);
  byte calibration_byte = read_data_byte();
  digitalWrite(OE_PIN, HIGH);
  set_data_pin_mode(OUTPUT);
}

enum byte_select{
 FUSE_LOW_BITS = 0b00,
 FUSE_HIGH_BITS = 0b11,
 FUSE_EXT_BITS = 0b10,
 LOCK_BITS = 0b01
};

byte reading_fuse_or_lock_bits(byte bs) {
  load_command(0b00000100);
  
  set_data_pin_mode(INPUT);
  digitalWrite(OE_PIN, LOW);
  digitalWrite(BS2_PIN, bitRead(bs, 1)? HIGH : LOW);
  digitalWrite(BS1_PIN, bitRead(bs, 0)? HIGH : LOW);

  delayMicroseconds(1);
  
  byte bs_byte = read_data_byte();

  digitalWrite(OE_PIN, HIGH);
  delayMicroseconds(1);
  set_data_pin_mode(OUTPUT);

  return bs_byte;
}

byte reading_lock_bits() {
  return reading_fuse_or_lock_bits(LOCK_BITS);
}

byte reading_fuse_low_bits() {
  return reading_fuse_or_lock_bits(FUSE_LOW_BITS);
}

byte reading_fuse_high_bits() {
  return reading_fuse_or_lock_bits(FUSE_HIGH_BITS);
}

byte reading_fuse_ext_bits() {
  return reading_fuse_or_lock_bits(FUSE_EXT_BITS);
}

struct signature {
  byte bytes[3];
};

struct signature reading_signature_bytes() {
  struct signature sig;

  load_command(0b00001000);

  for (int i = 0; i < 3; i++) {
    load_address_low_byte(i);

    set_data_pin_mode(INPUT);
    digitalWrite(OE_PIN, LOW);
    digitalWrite(BS1_PIN, LOW);
    delayMicroseconds(1);

    sig.bytes[i] = read_data_byte();

    digitalWrite(OE_PIN, HIGH);
    delayMicroseconds(1);
    set_data_pin_mode(OUTPUT);
  }

  return sig;
}

byte reading_calibration_byte() {
  load_command(0b00001000);
  digitalWrite(BS1_PIN, HIGH);
  
  load_address_low_byte(0x00);
  
  set_data_pin_mode(INPUT);
  digitalWrite(OE_PIN, LOW);

  byte calibration_byte = read_data_byte();

  digitalWrite(OE_PIN, HIGH);
  set_data_pin_mode(OUTPUT);

  return calibration_byte;
}

void setup() {
  Serial.begin(9600);
  init_programmer();
}

byte read_byte_from_host() {
  return Serial.read();
}

uint16_t read_uint16_from_host() {
  byte low_byte = Serial.read();
  byte high_byte = Serial.read();
  return (high_byte << 8) | low_byte;
}

void write_byte_to_host(byte data) {
  Serial.write(data);
}

void write_uint16_to_host(uint16_t data) {
  Serial.write(lowByte(data));
  Serial.write(highByte(data));
}


void loop() {
  if (Serial.available() > 0) {
    uint16_t cmd = read_uint16_from_host();
    uint16_t res = 0;
    switch (cmd) {
      case SYNC_COMMAND:
        res = 0;
        write_uint16_to_host(res);
        break;
      case ENTER_PROGRAMMING_MODE:
        res = enter_programming_mode_method_0();
        write_uint16_to_host(res);
        break;
      case EXIT_PROGRAMMING_MODE:
        exit_programming_mode_method_0();
        break;
      case PROGRAMMING_FLASH_WORD: {
        uint16_t addr = read_uint16_from_host();
        uint16_t flash_word = read_uint16_from_host();
        programming_flash_word(addr, flash_word);
      }
        break;
      case READING_FLASH_WORD: {
        uint16_t addr = read_uint16_from_host();
        uint16_t data = reading_flash_word(addr);
        write_uint16_to_host(data);
      }
        break;
      case PROGRAMMING_FLASH_PAGE: {
        uint16_t addr = read_uint16_from_host();
        programming_flash_page(addr, read_uint16_from_host);
      }
        break;
      case READING_EEPROM_BYTE: {
        uint16_t addr = read_uint16_from_host();
        byte data = reading_eeprom_byte(addr);
        write_byte_to_host(data);
      }
        break;
      case PROGRAMMING_EEPROM_BYTE: {
        uint16_t addr = read_uint16_from_host();
        byte data = read_byte_from_host();
        programming_eeprom_byte(addr, data);
      }
        break;
      case READING_EEPROM_PAGE: {
        uint16_t addr = read_uint16_from_host();
        reading_eeprom_page(addr, write_byte_to_host);
      }
        break;
      case PROGRAMMING_EEPROM_PAGE: {
        uint16_t addr = read_uint16_from_host();
        programming_eeprom_page(addr, read_byte_from_host);
      }
        break;
      case READING_LOCK_BITS: {
        byte lock_bits = reading_lock_bits();
        write_byte_to_host(lock_bits);
      }
        break;
      case PROGRAMMING_LOCK_BITS: {
        byte lock_bits = read_byte_from_host();
        programming_lock_bits(lock_bits);
      }
        break;
      case READING_FUSE_LOW_BITS: {
        byte fuse_low_bits = reading_fuse_low_bits();
        write_byte_to_host(fuse_low_bits);
      }
        break;
      case PROGRAMMING_FUSE_LOW_BITS: {
        byte fuse_low_bits = read_byte_from_host();
        programming_fuse_low_bits(fuse_low_bits);
      }
        break;
      case READING_FUSE_HIGH_BITS: {
        byte fuse_high_bits = reading_fuse_high_bits();
        write_byte_to_host(fuse_high_bits);
      }
        break;
      case PROGRAMMING_FUSE_HIGH_BITS: {
        byte fuse_high_bits = read_byte_from_host();
        programming_fuse_high_bits(fuse_high_bits);
      }
        break;
      case READING_FUSE_EXT_BITS: {
        byte fuse_ext_bits = reading_fuse_ext_bits();
        write_byte_to_host(fuse_ext_bits);
      }
        break;
      case PROGRAMMING_FUSE_EXT_BITS: {
        byte fuse_ext_bits = read_byte_from_host();
        programming_fuse_ext_bits(fuse_ext_bits);
      }
        break;
      case READING_SIGNATURE_BYTES: {
        struct signature bytes = reading_signature_bytes();
        write_byte_to_host(bytes.bytes[0]);
        write_byte_to_host(bytes.bytes[1]);
        write_byte_to_host(bytes.bytes[2]);
	write_byte_to_host(0);
      }
        break;
      case READING_CALIBRATION_BYTE: {
        byte calibration = reading_calibration_byte();
        write_byte_to_host(calibration);
      }
        break;
    }
  }
  else {
    delay(100);
  }
}
