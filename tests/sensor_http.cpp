// Keep member C's test fixtures independent of A's diagnostic endpoint.
#include <cassert>
#include <iostream>
#include "../FocusLink/Communication.cpp"

uint32_t clockMs = 0;
DeviceState deviceState{};
static SensorSnapshot fixture;
SensorSnapshot getSensorSnapshot() { return fixture; }
size_t readEcgSamples(uint32_t &, EcgSample *, size_t) { return 0; }

int main() {
  initCommunication();
  const auto rev = studyState.rev;
  const auto session = studySession();
  auto get = []() {
    http.handlers.at("/sensors")();
    assert(http.status == 200);
    std::cout << http.response << std::endl;
  };
  get();
  fixture.ppgId = 0x15;
  fixture.ppgSamples = 100;
  fixture.ppgValid = fixture.pulseValid = fixture.ppgOnline = fixture.fingerPresent = true;
  fixture.pulseRate = 73;
  fixture.red = 18012;
  get();
  assert(studyState.rev == rev && studySession() == session && studyMode() == 0);
}
