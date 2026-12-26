#pragma once
#define WIFI_AP 2
struct WifiStub{bool mode(int){return true;}bool softAP(const char*,const char*){return true;}int softAPIP(){return 0;}};
static WifiStub WiFi;
