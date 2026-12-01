#pragma once
#include "UI/RoulettePresentation.h"
namespace Tomb {
// SettingsController.ShowContent / HideContentAndClose, ARMv7 0x1de52c / 0x1dda98.
class SettingsPresentation {
public:
    float time=1;
    bool closing=false;
    void Open(){time=0;closing=false;}
    void Settle(){time=1;closing=false;}
    bool Ready()const{return !closing&&time+.000001f>=.45f;}
    void Close(){closing=true;time=0;}
    void Tick(float dt){time+=dt;}
    bool Closed()const{return closing&&time+.000001f>=.35f;}
    bool PanelVisible()const{return closing?time<.32f:time>=.2f;}
    float MaskOpacity()const{return .6f*(closing?1-Unit(time/.3f):Unit(time/.3f));}
    float Width(float width)const{return Dimension(width,width-6,300);}
    float Height(float height)const{return Dimension(height,height+8,2);}
    float GroupX(int group)const {
        const float x=closing?(time<.1f?Linear(0,-6,time/.1f):Linear(-6,200,(time-.1f)/.1f)):
            time<.36f?200:time<.42f?Linear(200,-6,(time-.36f)/.06f):Linear(-6,0,(time-.42f)/.03f);
        return group%2?-x:x;
    }
private:
    static float Unit(float t){return RoulettePresentation::Unit(t);}
    static float Linear(float a,float b,float t){return RoulettePresentation::Linear(a,b,t);}
    float Dimension(float normal,float overshoot,float collapsed)const {
        if(closing) {
            if(time<.1f)return normal;
            if(time<.2f){const float t=Unit((time-.1f)/.1f);return Linear(normal,overshoot,1-(1-t)*(1-t));}
            return Linear(overshoot,collapsed,(time-.2f)/.06f);
        }
        return time<.3f?collapsed:time<.36f?Linear(collapsed,overshoot,(time-.3f)/.06f):Linear(overshoot,normal,(time-.36f)/.06f);
    }
};
}
