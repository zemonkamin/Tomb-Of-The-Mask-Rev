#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace Tomb {
// MusicController.FadeAudio and its playback clock, independent of the audio device.
class MusicPlayback {
public:
    bool Start(double duration,double shift,float fadeSeconds) {
        if(!std::isfinite(duration)||duration<=0)return false;
        length=duration;position=Wrap(muted?0:shift,length);loaded=wanted=true;
        if(!muted){gain=0;Fade(1,fadeSeconds);}else remaining=0;
        return true;
    }
    void FadeOut(float seconds){wanted=false;if(!muted)Fade(0,seconds);}
    void Tick(float dt) {
        if(!std::isfinite(dt)||dt<=0||!loaded)return;
        position=Wrap(position+dt,length);
        if(remaining>0) {
            remaining=std::max(0.0f,remaining-dt);
            gain=(target-(target-origin)*(remaining/duration))*.8f;
        }
    }
    void SetMuted(bool value){muted=value;}
    static double Wrap(double value,double length) {
        if(!std::isfinite(value)||value<0||!std::isfinite(length)||length<=0)return 0;
        return std::fmod(value,length);
    }
    double Position()const{return position;}
    float Gain()const{return muted?0:gain;}
    bool Wanted()const{return wanted;}
    bool Muted()const{return muted;}
private:
    void Fade(float to,float seconds) {
        origin=gain;target=to;
        duration=std::isfinite(seconds)?std::max(0.0f,seconds):0;remaining=duration;
        if(duration==0)gain=to*.8f;
    }
    double position=0,length=0;
    float gain=.8f,origin=0,target=0,remaining=0,duration=0;
    bool loaded=false,wanted=false,muted=false;
};
enum class MusicScene { None,Menu,Map,Story,Arcade };
class MusicDirector {
public:
    bool Request(MusicScene scene,std::uint64_t run,double position) {
        if(scene==requested&&(scene!=MusicScene::Story||run==generation))return false;
        if(requested==MusicScene::Map)mapPosition=position;
        fadeOut=requested==MusicScene::None?0:requested==MusicScene::Menu?.7f:.3f;
        requested=scene;generation=run;remaining=fadeOut;pending=true;
        return true;
    }
    bool Tick(float dt) {
        if(!pending||!std::isfinite(dt)||dt<=0)return false;
        remaining=std::max(0.0f,remaining-dt);
        if(remaining>.000001f)return false;
        pending=false;return true;
    }
    MusicScene Scene()const{return requested;}
    float FadeOutTime()const{return fadeOut;}
    double Shift()const{return requested==MusicScene::Map?mapPosition:0;}
private:
    MusicScene requested=MusicScene::None;
    std::uint64_t generation=0;
    double mapPosition=0;
    float remaining=0,fadeOut=0;
    bool pending=false;
};
}
