#pragma once
#include <cassert>
enum { VSPI=1, MSBFIRST=1, SPI_MODE0=0 };
struct SPISettings { SPISettings(int,int,int){} };
inline unsigned transmitted=0;
class SPIClass {
public:
 explicit SPIClass(int){}
 void begin(int,int,int,int){}
 void end(){}
 void beginTransaction(SPISettings){}
 int pinSS(){return 9;}
 void transfer(byte){}
 // A full-duplex transfer would overwrite the display buffer.
 void transfer(void* data,uint32_t n){std::memset(data,0,n);}
 void writeBytes(const uint8_t*,uint32_t n){assert(n==480);transmitted+=n;}
};
