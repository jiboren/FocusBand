// Host-only checks: exercise B's real CST816S parser, gestures, font rasterizer,
// page renderer and SPI flush with synthetic inputs. No serial device is opened.
#include <cassert>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <vector>
#include "DisplayUI.cpp"
#include "EcgHistory.h"

uint32_t clockMs=0;
static focuslink::EcgHistory<512> fixture;
SensorSnapshot getSensorSnapshot(){return {};}
size_t readEcgSamples(uint32_t &cursor,EcgSample *out,size_t n){
    assert(n<=64);
    return fixture.read(cursor,out,n);
}

static void pollAt(unsigned ms, bool down, int x=120, int y=120){
    clockMs+=ms;
    Wire.touch(down,x,y);
    handleTouch();
    updateStudyState();
    updateDisplay();
}
static void tap(){pollAt(20,true);pollAt(45,false);}
static void swipe(int x,int y){
    pollAt(22,true);pollAt(55,true,x,y);pollAt(25,false);
}

int main(int argc,char** argv){
    // A padded row catches the old 480-byte overwrite without corrupting host memory.
    constexpr size_t frameBytes = LCD_1IN28_WIDTH * LCD_1IN28_HEIGHT * 2;
    std::vector<uint8_t> padded(frameBytes + 480, 0xA5);
    Paint_NewImage(padded.data(),240,240,0,UI_BG);
    Paint_SetScale(65);
    Paint_Clear(0x1234);
    for(size_t i=0;i<frameBytes;i+=2) assert(padded[i]==0x12 && padded[i+1]==0x34);
    assert(std::all_of(padded.begin()+frameBytes,padded.end(),[](uint8_t c){return c==0xA5;}));
    Paint_SetPixel(0,240,0);Paint_SetPixel(240,0,0);
    assert(padded[480]==0x12 && padded[frameBytes]==0xA5);
    studyBegin();
    initDisplay();
    assert(sUiStarted && Wire.starts==1 && deviceState.batteryPercent>0);
    assert(gPage==PAGE_HOME && studyMode()==0);
    // No gestureID, only coordinates. A missed I2C read is not a tap.
    Wire.failed=true;pollAt(20,true);Wire.failed=false;
    pollAt(20,false);pollAt(400,false);assert(studyMode()==0);
    tap();assert(studyMode()==0);pollAt(351,false);assert(studyMode()==1);
    tap();assert(studyWebCommand("pause",nullptr,nullptr));
    pollAt(370,false);assert(studyMode()==2); // web won the pending tap
    tap();pollAt(360,false);assert(studyMode()==1);
    tap();tap();assert(studyMode()==4 && gPage==PAGE_BREATH);
    pollAt(10000,false);assert(gPage==PAGE_HOME && studyState.completedRests==1);
    swipe(50,120);assert(gPage==PAGE_VITALS);
    swipe(190,120);assert(gPage==PAGE_HOME);
    swipe(200,120);assert(gPage==PAGE_HELP);
    tap();pollAt(360,false);assert(gPage==PAGE_HOME && studyMode()==1);
    pollAt(21000,false);assert(studyMode()==3);
    pollAt(20,true);pollAt(710,true);pollAt(800,true);pollAt(20,false);
    assert(studyState.ignoredCount==1 && studyMode()==1);
    swipe(120,200);assert(studyMode()==5);
    uint16_t color;
    assert(std::string(uiStatusText(studyState,clockMs,color))=="DONE");

    // Independent ECG readers. A discontinuity must start a fresh trace.
    fixture.append({0,4,2024,-24,true,false});
    fixture.append({0,8,2120,72,true,false});
    uiDrainEcg(true);assert(gEcgPlotCount==2 && gEcgPlot[1]==72);
    EcgSample batch[4];uint32_t other=0;
    assert(readEcgSamples(other,batch,4)==2 && batch[0].sequence==1);
    fixture.append({0,20,2100,52,true,true});uiDrainEcg(true);
    assert(gEcgPlotCount==1 && gEcgPlot[0]==52);
    fixture.append({0,24,0,0,false,false});uiDrainEcg(true);assert(gEcgPlotCount==0);
    SensorSnapshot s{};
    s.environmentValid=true;s.environment=0.75f;s.environmentMs=100;
    uiUpdateEnvPlot(s);uiUpdateEnvPlot(s);
    assert(gEnvPlotCount==1 && gEnvPlot[0]==0.75f);
    s.environmentValid=false;uiUpdateEnvPlot(s);assert(gEnvPlotCount==0);

    // Render actual 240x240 frames and guard both ends of the buffer.
    constexpr size_t pixels=LCD_1IN28_WIDTH*LCD_1IN28_HEIGHT;
    std::vector<uint16_t> buffer(pixels+2,0xACE1);
    auto *frame=buffer.data()+1;
    Paint_NewImage((uint8_t*)frame,240,240,0,UI_BG);
    Paint_SetScale(65);Paint_SetRotate(ROTATE_0);
    studyBegin();studyPrimaryAction();clockMs+=12000;updateStudyState();
    std::ofstream frames;
    if(argc>1) frames.open(argv[1],std::ios::binary);
    auto draw=[&](UiPage page){
        uiRender(page,s,studyState,deviceState,clockMs);
        assert(buffer.front()==0xACE1 && buffer.back()==0xACE1);
        auto before=buffer;
        transmitted=0;LCD_1IN28_Display(frame);
        assert(transmitted==2*pixels && buffer==before);
        assert(std::count(frame,frame+pixels,0)<(int)pixels-1500);
        if(frames.is_open()) frames.write((char*)frame,2*pixels);
        return before;
    };
    s.ppgValid=true;s.pulseRate=77;s.spo2=96;s.heartRate=88;
    const auto empty=draw(PAGE_HOME);
    s.pulseRate=64;s.spo2=93;s.heartRate=92;
    assert(draw(PAGE_HOME)==empty);  // all three derived metrics still invalid
    s.pulseValid=true;
    const auto pulse=draw(PAGE_HOME);assert(pulse!=empty);
    s.spo2Valid=true;
    assert(draw(PAGE_HOME)!=pulse);
    for(int i=0;i<PAGE_COUNT;++i) draw(UiPage(i));
    s.heartRateValid=s.hrvValid=s.ecgValid=s.adcOk=s.environmentValid=true;
    s.motionValid=true;s.hrv=37.0f;s.environment=12.5f;
    for(int i=0;i<200;++i) {
        const int16_t p=(i%80==40)?180:((i%80==43)?-100:0);
        fixture.append({0,28u+4u*i,uint16_t(2048+p),p,true,false});
        if(i%10==9) uiDrainEcg(true);
        s.environmentMs+=250;s.environment=12.5f*sinf(i/8.0f);uiUpdateEnvPlot(s);
    }
    assert(gEcgPlotCount==200 && gEnvPlotCount==60);
    for(int i=0;i<PAGE_COUNT;++i) draw(UiPage(i));
    uiDrainEcg(false);assert(gEcgPlotCount==0);
    heap_caps_free(gFrameBuffer);
    std::cout<<"PASS: touch, timer/web races, ECG readers, optical history, six pages, SPI buffer\n";
}
