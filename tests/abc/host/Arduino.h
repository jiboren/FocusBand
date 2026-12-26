#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <cmath>
#include <cstdio>
using std::isfinite;
#define PROGMEM
extern uint32_t clockMs;
inline uint32_t millis(){return clockMs;}
struct Monitor{template<class...T>void printf(T...args){} template<class T>void print(T){}template<class T>void println(T){}};
static Monitor Serial;
struct String:std::string {
  using std::string::string;
  template<class T> explicit String(T x):std::string(std::to_string(x)){}
  String(float v,int):std::string(std::to_string(v)){}
  bool reserve(size_t n){std::string::reserve(n);return true;}
  void toCharArray(char *b,size_t n){snprintf(b,n,"%s",c_str());}
};

// Peripheral stubs exist only in the host test include path.
using byte = uint8_t;
using uint = unsigned int;
#define IRAM_ATTR
enum { LOW=0, HIGH=1, INPUT=2, OUTPUT=3, INPUT_PULLUP=4, RISING=5 };
inline void pinMode(int,int){}
inline void digitalWrite(int,int){}
inline int digitalRead(int){return 0;}
inline void analogReadResolution(int){}
inline unsigned analogReadMilliVolts(int){return 1300;}
inline void analogWrite(int,int){}
inline void delay(unsigned ms){clockMs+=ms;}
inline void delayMicroseconds(unsigned){}
