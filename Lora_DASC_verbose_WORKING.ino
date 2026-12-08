// +RCV=<Address>,<Length>,<Data>,<RSSI>,<SNR>
// This code is meant to be compiled for an ESP32
// The program may freeze if the SSD1306 is not plugged in on startup

#define RXD2 16 //16
#define TXD2 17 // 17

// ======================== DISPLAY ONLY ==============
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 display(128, 64, &Wire, -1);
// ====================================================


char delimiters[3] = {',','+','='};

typedef struct msgPacket{
  char type[5]; // AT Command type (RCV, OK, ERR, etc)
  uint16_t addr; // address of message (0-65535)
  uint8_t len; // bytes in msg (max 240)
  char msg[241]; // contents of msg 15
  int16_t rssi; // signal strength
  int16_t snr; // signal to noise ratio
};

int timer = 0;

// Legacy send mechanism
int go = 0; 
String input = ""; 

void setup() {
  Serial.begin(115200); // my comms
  Serial2.begin(115200, SERIAL_8N1, RXD2, TXD2); // lora comms

  pinMode(2,OUTPUT);

  // DISPLAY ONLY ====================================
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.setTextColor(WHITE);
  display.print("Ready");
  display.display();
  // =================================================
}

void loop() {
  // Receiving
//  while (Serial2.available()) {
//    char temp = Serial2.read(); // read byte
//      incoming+=char(temp); // store
//      
//      if(temp==0x0A){ // if the last char was a new line command, then reset the message
//      if(incoming.substring(0,4).equals("+RCV")){
//        filtered = "Message: " + incoming.substring(9,9+incoming.substring(7,8).toInt());
//      }
//      if(incoming.substring(0,3).equals("+OK")){
//        filtered = "Sent!";  
//      }
//      Serial.println(filtered); // prints out the exact string sent in the sender's SEND commmand
// 
//      incoming="";
//      }
//  }
  if(Serial2.available()){ // deparse recv msg
    
    msgPacket packet = {0};
    uint8_t structIndex = 0; // what part of the packet are we filling
    uint8_t msgIndex = 0; // where in the data packet are we (if thats what were filling)
    char incomingByte;
    char temp[241]; // where we store info while we are still loading it in before we add it to the packet
    bool done = 0; // is this message something we care about or is it stupid like a +OK
    
    while(Serial2.available() && !done){ // if we are not finished with the message
      
      incomingByte = char(Serial2.read()); // get byte from UART RX buf
      bool validChar = 1; // is this data we want or just a delimiter
      
      for(int i=0; i<sizeof(delimiters); i++){ // check if its a delimiter
        if(incomingByte == delimiters[i] || (incomingByte == '\n' && structIndex > 5)){
          validChar = 0;
        }  
      }
      
      if(validChar){
        if (validChar && msgIndex < 240) {
            temp[msgIndex++] = incomingByte;
            temp[msgIndex] = '\0';
        }
      }else{
        switch (structIndex){
          case 0:
            Serial.println("Incoming");
            digitalWrite(2,1);
            timer = millis();
            // do nothing, this just means we recieved a message but have no info yet
            break;
          case 1: // type
            strcpy(packet.type, temp);
            break;
          case 2: //address
            packet.addr = atoi(temp);
            break;
          case 3: //length
            packet.len = atoi(temp);
            break;
          case 4: //data
            strcpy(packet.msg, temp);
            break;
          case 5: //RSSI
            packet.rssi = atoi(temp);
            break;
          case 6: //SNR
            packet.snr = atoi(temp);
            break;
        }
        structIndex++;
        temp[0] = '\0'; // reset temp
        msgIndex = 0;
        if(!strcmp(packet.type, "OK")){ // We only get this from sending a cmd and getting a repsonse code
           Serial.println("OK response");
           done=1;
        }
        if(!strcmp(packet.type, "ERR") && structIndex > 1){ //
           Serial.println("ERROR");
           uint8_t errCode = packet.addr;
           String Emsg = "";
           switch (errCode){
             case 1:
                Emsg = "There is not enter or 0x0D 0x0A in the end of the AT Command.";
                break;
             case 2:
                Emsg = "The head of AT command is not AT string";
                break;
             case 4:
                Emsg = "Unknown command";
                break;
             case 5:
                Emsg = "The data to be sent does not match the actual length";
                break;
             case 10:
                Emsg = "TX is over times.";
                break;
             case 12:
                Emsg = "CRC error.";
                break;
             case 13:
                Emsg = "TX data exceeds 240bytes.";
                break;
             case 14:
                Emsg = "Failed to write flash memory.";
                break;
             case 15:
                Emsg = "Unknown failure.";
                break;
             case 17:
                Emsg = "Last TX was not completed";
                break;
             case 18:
                Emsg = "Preamble value is not allowed.";
                break;
             case 19:
                Emsg = "RX failed, Header error";
                break;
             case 20:
                Emsg = "The time setting value of the Smart receiving power saving mode is not allowed.";
                break;
           }
           //strcpy(packet.msg, Emsg);
           Serial.println(Emsg);
           done=1;
        }
      }
    } // end while serial.available()
    output(packet); // print
  } // end if serial.available()

  if(millis() - timer > 100){
    digitalWrite(2, 0);  
  }
  
  // Sending
 while (Serial.available()) { // keep writing characters until buffer is empty
    input+= char(Serial.read()); //idk if we need to cast this or not
    go=1; // prime end word
 }
 if(go){ // end word
   SEND(input);
   input="";
   go=0;
 }
  //delay(2000);
  //SEND("20");
  //delay(2000);
  //SEND("0");
}


void SEND(String message){
  Serial2.print(String("AT+SEND=0,"+String(message.length())+","));
  Serial2.print(message);
  Serial2.write(0x0D);
  Serial2.write(0x0A);
}

void output(msgPacket &pck){
  Serial.print("TYPE: ");
  Serial.println(pck.type);
  Serial.println("ADDR: " + String(pck.addr));
  Serial.println("LEN: " + String(pck.len));
  Serial.print("DATA: ");
  Serial.println(pck.msg);
  Serial.println("RSSI: " + String(pck.rssi));
  Serial.println("SNR: " + String(pck.snr));
  Serial.println();

  // DISPLAY ONLY ===================
  display.clearDisplay();
  display.setCursor(0, 0);
  
  display.print("TYPE: ");
  display.println(pck.type);
  display.println("ADDR: " + String(pck.addr));
  display.println("LEN: " + String(pck.len));
  display.print("DATA: ");
  display.println(pck.msg);
  display.println("RSSI: " + String(pck.rssi));
  display.println("SNR: " + String(pck.snr));

  display.display();
  // ================================
}
