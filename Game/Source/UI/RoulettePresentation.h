#pragma once
#include <algorithm>
#include <cmath>
namespace Tomb {
// Timings and motion targets from RouletteController.ShowContent/HideContent.
// This state is cosmetic; the reserved outcome and settlement remain in GameSession.
class RoulettePresentation {
public:
    enum Phase { Rest,Opening,Spinning,Winning,Prize,Closing };
    Phase phase=Rest;
    float time=0;
    bool boxed=false,introduction=false;
    void Reset(){phase=Rest;time=0;boxed=introduction=false;}
    void Open(){Reset();phase=Opening;}
    void Spin(){phase=Spinning;time=0;}
    void Win(bool box,bool tutor){phase=Winning;time=0;boxed=box;introduction=tutor;}
    void Close(){phase=Closing;time=0;}
    void Tick(float dt){if(std::isfinite(dt)&&dt>0)time+=dt;}
    static float Unit(float t){return std::max(0.0f,std::min(1.0f,t));}
    static float Linear(float a,float b,float t){return a+(b-a)*Unit(t);}
    static float In(float a,float b,float t){t=Unit(t);return a+(b-a)*t*t;}
    bool Ready() const {return phase==Rest||(phase==Prize&&time+0.000001f>=ReadyTime());}
    float ReadyTime() const {return (boxed?.95f:.25f)+(introduction?.5f:0);}
    bool WheelVisible() const {return phase==Opening||phase==Spinning||phase==Winning;}
    bool PrizeVisible() const {return phase==Rest||phase==Prize||phase==Closing;}
    bool ContentVisible() const {return phase!=Prize||!boxed||time+.000001f>=.65f;}
    bool BoxVisible() const {return phase==Prize&&boxed&&time>=.16f&&time<.65f;}
    float MaskOpacity() const {return phase==Opening?.6f*Unit(time/.3f):phase==Closing?.6f*(1-Unit(time/.3f)):.6f;}
    float WheelY() const {
        if(phase==Opening)return time<.29f?210:time<.41f?Linear(210,-6,(time-.29f)/.12f):In(-6,0,(time-.41f)/.06f);
        if(phase==Winning)return time<1?0:time<1.1f?In(0,40,(time-1)/.1f):Linear(40,-210,(time-1.1f)/.1f);
        return 0;
    }
    float RowX(bool positive) const {
        const float side=positive?1.0f:-1.0f;
        if(phase==Prize)return side*(time<.16f?200:time<.22f?Linear(200,-6,(time-.16f)/.06f):In(-6,0,(time-.22f)/.03f));
        if(phase==Closing)return side*200*Unit(time/.1f);
        return 0;
    }
    float BackgroundWidth() const {
        if(phase==Prize)return time<.1f?300:time<.16f?Linear(300,108,(time-.1f)/.06f):Linear(108,114,(time-.16f)/.03f);
        if(phase==Closing)return time<.1f?Linear(114,108,time/.1f):Linear(108,300,(time-.1f)/.1f);
        return 114;
    }
    float BackgroundHeight() const {
        if(phase==Prize)return time<.1f?2:time<.16f?Linear(2,112,(time-.1f)/.06f):Linear(112,104,(time-.16f)/.03f);
        if(phase==Closing)return time<.1f?Linear(104,112,time/.1f):Linear(112,2,(time-.1f)/.1f);
        return 104;
    }
    float BoxScale() const {return time<.35f?1:time<.45f?Linear(1,1.1f,(time-.35f)/.1f):Linear(1.1f,.5f,(time-.45f)/.2f);}
    float ContentScale() const {return phase==Prize&&boxed?(time<.85f?Linear(.5f,1.1f,(time-.65f)/.2f):Linear(1.1f,1,(time-.85f)/.1f)):1;}
};
}
