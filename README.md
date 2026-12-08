This is the code for the DASC LoRa board.

This uses an ESP32 to communicate between a Rylr998 over UART(Serial 2)

The board sends and receives data over USB(Serial 1) through a host computer

A received packet is of the form:

typedef struct msgPacket{
  char type[5]; // AT Command type (RCV, OK, ERR, etc)
  uint16_t addr; // address of message (0-65535)
  uint8_t len; // bytes in msg (max 240)
  char msg[241]; // contents of msg 15
  int16_t rssi; // signal strength
  int16_t snr; // signal to noise ratio
};
