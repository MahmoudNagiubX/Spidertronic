#pragma once
// Adapted numeric motion definitions from dorianborian/sesame-robot,
// firmware/movement-sequences.h (Apache-2.0). Timing and execution modified.
#include <stdint.h>
#include <string.h>
#include <initializer_list>
namespace Motion {
enum Servo : uint8_t {R1,R2,L1,L2,R4,R3,L3,L4};
struct Change {uint8_t channel; uint8_t angle;};
struct Frame {uint8_t a[8]; uint16_t wait;};
struct Plan {
  Frame f[64]; uint8_t count=0; bool valid=true;
  uint8_t p[8]={90,90,90,90,90,90,90,90};
  void add(uint16_t ms,std::initializer_list<Change> edits){
    if(count>=64){valid=false;return;}
    for(auto e:edits){if(e.channel>=8||e.angle>180){valid=false;return;}p[e.channel]=e.angle;}
    memcpy(f[count].a,p,8); f[count++].wait=ms;
  }
  void rest(){add(400,{{R1,90},{R2,90},{L1,90},{L2,90},{R4,90},{R3,90},{L3,90},{L4,90}});}
  void stand(){add(400,{{R1,135},{R2,45},{L1,45},{L2,135},{R4,0},{R3,180},{L3,0},{L4,180}});}
  bool build(const char* cmd,const uint8_t* start){
    count=0; valid=true; memcpy(p,start,8);
    if(!strcmp(cmd,"rest")){rest();return true;}
    if(!strcmp(cmd,"stand")){stand();return true;}
    // Every gait starts from a known stand pose; one gait cycle per command.
    stand();
    if(!strcmp(cmd,"forward")){
      add(250,{{R3,135},{L3,45},{R2,100},{L1,25}});
      add(250,{{R3,135},{L3,0}});add(250,{{L4,135},{L2,90},{R4,0},{R1,180}});
      add(250,{{R2,45},{L1,90}});add(250,{{R4,45},{L4,180}});
      add(250,{{R3,180},{L3,45},{R2,90},{L1,0}});add(250,{{L2,135},{R1,90}});
    }else if(!strcmp(cmd,"backward")){
      add(250,{{R3,135},{L3,0}});add(250,{{L4,135},{L2,135},{R4,0},{R1,90}});
      add(250,{{R2,90},{L1,0}});add(250,{{R4,45},{L4,180}});
      add(250,{{R3,180},{L3,45},{R2,45},{L1,90}});add(250,{{L2,90},{R1,180}});
    }else if(!strcmp(cmd,"left")){
      add(250,{{R3,135},{L4,135}});add(250,{{R1,180},{L2,180}});add(250,{{R3,180},{L4,180}});add(250,{{R1,135},{L2,135}});
      add(250,{{R4,45},{L3,45}});add(250,{{R2,90},{L1,90}});add(250,{{R4,0},{L3,0}});add(250,{{R2,45},{L1,45}});
    }else if(!strcmp(cmd,"right")){
      add(250,{{R4,45},{L3,45}});add(250,{{R2,0},{L1,0}});add(250,{{R4,0},{L3,0}});add(250,{{R2,45},{L1,45}});
      add(250,{{R3,135},{L4,135}});add(250,{{R1,90},{L2,90}});add(250,{{R3,180},{L4,180}});add(250,{{R1,135},{L2,135}});
    }else if(!strcmp(cmd,"wave")){
      add(200,{{R4,80},{L3,180},{L2,90},{R1,100}});add(300,{});
      for(int i=0;i<4;i++){add(300,{{L3,180}});add(300,{{L3,100}});}
    }else if(!strcmp(cmd,"dance")){
      rest();add(300,{{R4,160},{R3,160},{L3,10},{L4,10}});
      for(int i=0;i<5;i++){add(300,{{R4,115},{R3,115},{L3,10},{L4,10}});add(300,{{R4,160},{R3,160},{L3,65},{L4,65}});}
    }else if(!strcmp(cmd,"swim")){
      rest();for(int i=0;i<4;i++){add(400,{{R1,135},{R2,45},{L1,45},{L2,135}});add(400,{{R1,90},{R2,90},{L1,90},{L2,90}});}
    }else if(!strcmp(cmd,"pushup")){
      add(500,{{L1,0},{R1,180},{L3,90},{R3,90}});for(int i=0;i<4;i++){add(600,{{L3,0},{R3,180}});add(500,{{L3,90},{R3,90}});}
    }else if(!strcmp(cmd,"bow")){
      add(600,{{L1,0},{R1,180},{L3,0},{R3,180},{L2,180},{R2,0},{R4,0},{L4,180}});add(3000,{{L3,90},{R3,90}});
    }else if(!strcmp(cmd,"cute")){
      add(200,{{L2,160},{R2,20},{R4,180},{L4,0},{L1,0},{R1,180},{L3,180},{R3,0}});
      for(int i=0;i<5;i++){add(300,{{R4,180},{L4,45}});add(300,{{R4,135},{L4,0}});}
    }else if(!strcmp(cmd,"freaky")){
      add(200,{{L1,0},{R1,180},{L2,180},{R2,0},{R4,90},{R3,0}});for(int i=0;i<3;i++){add(400,{{R3,25}});add(400,{{R3,0}});}
    }else if(!strcmp(cmd,"shake")){
      add(200,{{R1,135},{L1,45},{L3,90},{R3,90},{L2,90},{R2,90}});for(int i=0;i<5;i++){add(300,{{R4,45},{L4,135}});add(300,{{R4,0},{L4,180}});}
    }else if(!strcmp(cmd,"shrug")){
      add(1000,{{R3,90},{R4,90},{L3,90},{L4,90}});add(1500,{{R3,0},{R4,180},{L3,180},{L4,0}});
    }else if(!strcmp(cmd,"point")){
      // Supported-only test pose. Split hip and knee changes to avoid one large
      // simultaneous transition; keep within the source pose's calibrated range.
      add(350,{{R2,100},{L1,25},{L2,90}});
      add(350,{{R4,80},{R3,170},{L3,145}});
      add(1200,{});
    }else if(!strcmp(cmd,"worm")){
      // Supported-only reduced-range worm test. Avoid the original 0/180 hip
      // extremes and stage the four knees into neutral in two diagonal pairs.
      add(350,{{R1,160},{R2,20},{L1,20},{L2,160}});
      add(350,{{R4,90},{L4,90}});
      add(350,{{R3,90},{L3,90}});
      for(int i=0;i<4;i++){
        add(350,{{R4,60},{R3,60},{L3,120},{L4,120}});
        add(350,{{R4,120},{R3,120},{L3,60},{L4,60}});
      }
    }else if(!strcmp(cmd,"dead")){
      add(200,{{R3,90},{R4,90},{L3,90},{L4,90}});return valid;
    }else if(!strcmp(cmd,"crab")){
      add(300,{{R1,90},{R2,90},{L1,90},{L2,90},{R4,0},{R3,180},{L3,45},{L4,135}});
      for(int i=0;i<5;i++){add(300,{{R4,45},{R3,135},{L3,0},{L4,180}});add(300,{{R4,0},{R3,180},{L3,45},{L4,135}});}
    }else{return false;}
    stand();return valid;
  }
};
inline bool gait(const char* c){return !strcmp(c,"forward")||!strcmp(c,"backward")||!strcmp(c,"left")||!strcmp(c,"right");}
inline bool basic(const char* c){return gait(c)||!strcmp(c,"stand")||!strcmp(c,"rest");}
}
