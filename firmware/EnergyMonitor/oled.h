#pragma once
#include <SPI.h>
// SSD1306 128x64 four-wire SPI. TX initialization is NOT display detection.
class Oled {
  bool ready=false;
  uint8_t pixels[1024]={};
  void cmd(uint8_t b) {
    SPI.beginTransaction(SPISettings(1000000,MSBFIRST,SPI_MODE0));
    digitalWrite(OLED_DC,LOW);digitalWrite(OLED_CS,LOW);
    SPI.transfer(b);digitalWrite(OLED_CS,HIGH);SPI.endTransaction();
  }
  void point(int x,int y) { if(x>=0&&x<128&&y>=0&&y<64) pixels[x+(y/8)*128]|=1<<(y%8); }
public:
  bool begin() {
    pinMode(OLED_CS,OUTPUT);digitalWrite(OLED_CS,HIGH);
    pinMode(OLED_DC,OUTPUT);digitalWrite(OLED_DC,LOW);
    pinMode(OLED_RST,OUTPUT);digitalWrite(OLED_RST,HIGH);
    SPI.begin(OLED_SCK,-1,OLED_MOSI,OLED_CS);
    delay(10);digitalWrite(OLED_RST,LOW);delay(10);digitalWrite(OLED_RST,HIGH);delay(20);
    const uint8_t init[]={0xae,0xd5,0x80,0xa8,0x3f,0xd3,0,0x40,0x8d,0x14,
      0x20,0,0xa1,0xc8,0xda,0x12,0x81,0x7f,0xd9,0xf1,0xdb,0x40,0xa4,0xa6,0xaf};
    for(uint8_t c:init)cmd(c);
    ready=true;return true; // Four-wire SPI has no acknowledgement/readback here.
  }
  void clear() { memset(pixels,0,sizeof(pixels)); }
  void text(int x,int y,const char* s,int scale=2) {
    // Five rows of three bits. Deliberately small font for embedded readability.
    const char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .:-+/%_?";
    const uint16_t glyphs[]={
      0b010101111101101,0b110101110101110,0b011100100100011,0b110101101101110,
      0b111100110100111,0b111100110100100,0b011100101101011,0b101101111101101,
      0b111010010010111,0b001001001101010,0b101101110101101,0b100100100100111,
      0b101111111101101,0b101111111111101,0b010101101101010,0b110101110100100,
      0b010101101111011,0b110101110101101,0b011100010001110,0b111010010010010,
      0b101101101101111,0b101101101101010,0b101101111111101,0b101101010101101,
      0b101101010010010,0b111001010100111,
      0b111101101101111,0b010110010010111,0b110001010100111,0b110001010001110,
      0b101101111001001,0b111100110001110,0b011100111101111,0b111001010010010,
      0b111101111101111,0b111101111001110,0,0b000000000000010,
      0b000010000010000,0b000000111000000,0b000010111010000,
      0b001001010100100,0b101001010100101,0b000000000000111,0b110001010000010};
    while(*s && x+3*scale<=128) {
      char c=toupper((unsigned char)*s++); const char* p=strchr(alphabet,c);
      uint16_t g=glyphs[p ? p-alphabet : sizeof(glyphs)/sizeof(glyphs[0])-1];
      for(int r=0;r<5;r++) for(int col=0;col<3;col++) if(g&(1<<(14-r*3-col)))
        for(int dy=0;dy<scale;dy++) for(int dx=0;dx<scale;dx++) point(x+col*scale+dx,y+r*scale+dy);
      x+=4*scale;
    }
  }
  bool show() {
    if(!ready)return false;
    cmd(0x21);cmd(0);cmd(127);cmd(0x22);cmd(0);cmd(7);
    SPI.beginTransaction(SPISettings(1000000,MSBFIRST,SPI_MODE0));
    digitalWrite(OLED_DC,HIGH);digitalWrite(OLED_CS,LOW);
    for(uint8_t b:pixels)SPI.transfer(b);
    digitalWrite(OLED_CS,HIGH);SPI.endTransaction();
    return true; // Transmitted, not proof that a screen is connected or rendering.
  }
};
