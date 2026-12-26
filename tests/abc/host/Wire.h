#pragma once
#include <cassert>
struct TestWire {
 int starts=0, pos=0;
 bool failed=false;
 byte data[6]={};
 void begin(int sda,int scl,unsigned hz){++starts;assert(sda==6&&scl==7&&hz==400000);}
 void end(){}
 void beginTransmission(int){}
 void write(byte){}
 void write(const byte*,size_t){}
 int endTransmission(bool=true){return failed;}
 size_t requestFrom(int,size_t n,bool=true){pos=0;return n;}
 int read(){assert(pos<6);return data[pos++];}
 void touch(bool down,int x,int y) {
   data[0]=0; // No hardware gesture ID
   data[1]=down?1:0;
   data[2]=x>>8; data[3]=x;
   data[4]=y>>8; data[5]=y;
 }
};
inline TestWire Wire;
