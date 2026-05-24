vim atmega328p_programmer.ino
arduino-cli compile -b arduino:avr:mega && arduino-cli upload . -b arduino:avr:mega --port /dev/ttyUSB0
