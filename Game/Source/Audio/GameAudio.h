#pragma once
#include <xaudio2.h>
#include <wrl/client.h>
#include <map>
#include <vector>
#include <string>
#include "Audio/MusicPlayback.h"
namespace Tomb {
class GameAudio {
public:
    GameAudio();
    ~GameAudio();
    void Play(const std::wstring& filename, bool loop=false,float volume=1,float pitch=1);
    bool SetMusic(const std::wstring& filename,float fadeSeconds=2,double shift=0,bool restart=false);
    void FollowScene(MusicScene scene,std::uint64_t run,const std::wstring& audioFolder,float dt);
    void FadeMusicOut(float seconds);
    void PauseEffects(bool paused);
    void StopEffects();
    const MusicPlayback& MusicState()const{return playback;}
    std::uint64_t MusicSamplesPlayed()const;
    size_t EffectVoiceCount()const{return voices.size()+effectLoops.size();}
    void Update(float dt);
    void SetMuted(bool musicMuted,bool soundMuted);
    void SetEffectLoop(unsigned id,const std::wstring& filename,float volume);
    void KeepEffectLoops(const std::vector<unsigned>& ids);
    void Suspend();
    void Resume();
private:
    struct Sound { WAVEFORMATEX format;std::vector<unsigned char> bytes; };
    const Sound* Load(const std::wstring& filename);
    IXAudio2SourceVoice* CreateVoice(const Sound& sound,bool loop,unsigned startFrame=0);
    void SeekMusic();
    bool ReserveEffectVoice();
    struct EffectLoop { IXAudio2SourceVoice* voice=nullptr;std::wstring filename;float volume=0;bool paused=false; };
    std::map<unsigned,EffectLoop> effectLoops;
    Microsoft::WRL::ComPtr<IXAudio2> engine;
    IXAudio2MasteringVoice* mastering=nullptr;
    IXAudio2SourceVoice* music=nullptr;
    std::vector<IXAudio2SourceVoice*> voices;
    std::vector<IXAudio2SourceVoice*> pausedVoices;
    std::map<std::wstring,Sound> sounds;
    std::wstring musicFile;
    MusicPlayback playback;
    MusicDirector director;
    bool musicMuted=false,soundMuted=false,effectsPaused=false;
};
}
