#pragma once
#define WIFI_AP 2
struct WifiStub{int attempts=0;bool available=true;bool mode(int){++attempts;return available;}bool softAP(const char*,const char*){return true;}int softAPIP(){return 0;}};
static WifiStub WiFi;