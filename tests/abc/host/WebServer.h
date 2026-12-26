#pragma once
#include <map>
#include <functional>
#define HTTP_GET 1
#define HTTP_POST 2
struct WebServer {
 std::map<std::string,std::function<void()>> handlers;
 std::map<std::string,String> args;
 int status=0;
 std::string response;
 WebServer(int){}
 void on(const char *path,int,std::function<void()> f){handlers[path]=f;}
 bool hasArg(const char *key){return args.count(key)!=0;}
 String arg(const char *key){return hasArg(key)?args[key]:String();}
 void send(int s,const char*,const String &j){response=j;status=s;}
 void send_P(int s,const char*,const char *j){response=j;status=s;}
 void sendHeader(const char*,const char*){}
 void begin(){}
 void handleClient(){}
};
