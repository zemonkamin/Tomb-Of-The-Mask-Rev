#pragma once
#include "UI/RoulettePresentation.h"
namespace Tomb {
// CoinsShopController.ShowContent / HideContentAndClose: 0x2a0264 / 0x29fa90.
class CoinsShopPresentation {
public:
    float time=1;
    bool closing=false;
    void Open(){time=0;closing=false;}
    void Settle(){time=1;closing=false;}
    void Tick(float dt){if(std::isfinite(dt)&&dt>0)time+=dt;}
    bool Ready()const{return !closing&&time+.000001f>=.45f;}
    void Close(){if(Ready()){closing=true;time=0;}}
    bool Closed()const{return closing&&time+.000001f>=.35f;}
    bool PanelVisible()const{return closing?time<.32f:time>=.2f;}
    bool ContentVisible()const{return closing?time<.1f:time>=.42f;}
    bool ContentMaskVisible()const{return closing?time<.1f:time>=.42f&&time<.45f;}
    // ShowContent disables this GameObject after .03 s of its .1 s fade.
    // Retain that interrupted alpha when the close coroutine reactivates it.
    float ContentMaskOpacity()const{return closing?Linear(.7f,1,time/.1f):1-Unit((std::min(time,.45f)-.42f)/.1f);}
    float MaskOpacity()const{return .6f*(closing?1-Unit(time/.3f):Unit(time/.3f));}
    float Width(float normal)const{return Dimension(normal,normal-6,300);}
    float Height(float normal)const{return Dimension(normal,normal+8,2);}
    float HeaderX()const {
        if(closing)return time<.1f?Out(0,-6,time/.1f):Linear(-6,220,(time-.1f)/.1f);
        return time<.36f?220:time<.42f?Linear(220,-6,(time-.36f)/.06f):RoulettePresentation::In(-6,0,(time-.42f)/.03f);
    }
    float CoinsY()const {
        if(closing)return time<.1f?Linear(-12,-18,time/.1f):Linear(-18,12,(time-.1f)/.1f);
        return time<.36f?12:time<.42f?Linear(12,-18,(time-.36f)/.06f):Linear(-18,-12,(time-.42f)/.03f);
    }
private:
    static float Unit(float value){return RoulettePresentation::Unit(value);}
    static float Linear(float a,float b,float t){return RoulettePresentation::Linear(a,b,t);}
    static float Out(float a,float b,float t){t=Unit(t);return a+(b-a)*(1-(1-t)*(1-t));}
    float Dimension(float normal,float overshoot,float collapsed)const {
        if(closing) {
            if(time<.1f)return normal;
            if(time<.2f)return Out(normal,overshoot,(time-.1f)/.1f);
            return Linear(overshoot,collapsed,(time-.2f)/.06f);
        }
        if(time<.3f)return collapsed;
        if(time<.36f)return Linear(collapsed,overshoot,(time-.3f)/.06f);
        if(time<.42f)return overshoot;
        return Linear(overshoot,normal,(time-.42f)/.03f);
    }
};
}
