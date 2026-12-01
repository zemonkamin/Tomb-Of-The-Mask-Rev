#pragma once
#include "Gameplay/Missions.h"
#include "UI/RoulettePresentation.h"
namespace Tomb {
class MissionPresentation {
public:
    float time=1,changeTime=0;
    bool closing=false,introduction=false,changeIntroduction=false;
    int changingSlot=-1;
    MissionInfo previous;
    void Open(bool intro){time=0;closing=false;introduction=intro;changingSlot=-1;}
    void Settle(){time=1;closing=false;changingSlot=-1;}
    bool Ready()const{return !closing&&time+.000001f>=(introduction?.75f:.45f)&&changingSlot<0;}
    void Change(int slot,const MissionInfo& old,bool intro){changingSlot=slot;previous=old;changeTime=0;changeIntroduction=intro;}
    void Close(){closing=true;time=0;}
    void Tick(float dt) {
        time+=dt;
        if(changingSlot>=0){changeTime+=dt;if(changeTime+.000001f>=(changeIntroduction?.6f:.4f))changingSlot=-1;}
    }
    bool Closed()const{return closing&&time+.000001f>=.35f;}
    bool PanelVisible()const{return closing?time<.32f:time>=.2f;}
    float MaskOpacity()const{return .6f*(closing?1-RoulettePresentation::Unit(time/.3f):RoulettePresentation::Unit(time/.3f));}
    float Width()const {
        if(closing)return time<.1f?152:time<.16f?Linear(152,146,(time-.1f)/.06f):time<.2f?146:Linear(146,300,(time-.2f)/.06f);
        return time<.3f?300:time<.36f?Linear(300,146,(time-.3f)/.06f):Linear(146,152,(time-.36f)/.06f);
    }
    float Height()const {
        if(closing)return time<.1f?154:time<.16f?Linear(154,162,(time-.1f)/.06f):time<.2f?162:Linear(162,2,(time-.2f)/.06f);
        return time<.3f?2:time<.36f?Linear(2,162,(time-.3f)/.06f):Linear(162,154,(time-.36f)/.06f);
    }
    float GroupX(bool right)const {
        const float left=closing?(time<.1f?Out(0,6,time/.1f):Linear(6,-200,(time-.1f)/.1f)):
            time<.36f?-200:time<.42f?Linear(-200,6,(time-.36f)/.06f):RoulettePresentation::In(6,0,(time-.42f)/.03f);
        return right?-left:left;
    }
    float NodeX(int slot,bool old)const {
        if(slot!=changingSlot)return GroupX(false);
        if(old)return changeTime<.1f?Out(0,-6,changeTime/.1f):Linear(-6,200,(changeTime-.1f)/.1f);
        return changeTime<.3f?-200:Linear(-200,0,(changeTime-.3f)/.1f);
    }
private:
    static float Linear(float a,float b,float t){return RoulettePresentation::Linear(a,b,t);}
    static float Out(float a,float b,float t){t=RoulettePresentation::Unit(t);return a+(b-a)*(1-(1-t)*(1-t));}
};
}
