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