#pragma once
#include "UI/SettingsPresentation.h"
namespace Tomb {
class LanguagePresentation:public SettingsPresentation {
public:
    float GroupX(int group)const {
        float x;
        if(closing) {
            const float t=RoulettePresentation::Unit(time/.1f);
            x=time<.1f?-6*(1-(1-t)*(1-t)):RoulettePresentation::Linear(-6,200,(time-.1f)/.1f);
        } else x=time<.36f?200:time<.42f?RoulettePresentation::Linear(200,-6,(time-.36f)/.06f):RoulettePresentation::In(-6,0,(time-.42f)/.03f);
        return group%2?-x:x;
    }
};
}
