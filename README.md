This is the code for the DASC LoRa board.

This uses an ESP32 to communicate between a Rylr998 over UART(Serial 2)

The board sends and receives data over USB(Serial 1) through a host computer

Connect the SSD1306 SDA,SCL to ESP32 pins 21,22. Connect LoRa (TX,RX) to ESP32 pins (RX2,TX2). Optional LED on Pin 2

<p>A received packet is of the form:</p>

<p>typedef struct msgPacket{</p>
<p>  char type[5]; // AT Command type (RCV, OK, ERR, etc)</p>
<p>  uint16_t addr; // address of message (0-65535)</p>
<p>  uint8_t len; // bytes in msg (max 240)</p>
<p>  char msg[241]; // contents of msg 15</p>
<p>  int16_t rssi; // signal strength</p>
<p>  int16_t snr; // signal to noise ratio</p>
<p>};</p>
