#pragma once
#include <string>
namespace Tomb {
struct SoundCue {
    std::wstring name;
    float volume=1,pitch=1;
    SoundCue()=default;
    SoundCue(const wchar_t* clip,float level=1,float frequency=1):name(clip),volume(level),pitch(frequency){}
    bool operator==(const wchar_t* clip) const { return name==clip; }
};
}
