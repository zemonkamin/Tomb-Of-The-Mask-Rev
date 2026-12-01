#include "Audio/GameAudio.h"
#include <fstream>
#include <cstring>
#include <algorithm>
#include <cmath>
namespace Tomb {
GameAudio::GameAudio(){if(SUCCEEDED(XAudio2Create(&engine,0,XAUDIO2_DEFAULT_PROCESSOR)))engine->CreateMasteringVoice(&mastering);}
GameAudio::~GameAudio(){for(auto v:voices)v->DestroyVoice();for(auto& loop:effectLoops)loop.second.voice->DestroyVoice();if(music)music->DestroyVoice();if(mastering)mastering->DestroyVoice();}
void GameAudio::StopEffects(){for(auto v:voices)v->DestroyVoice();voices.clear();pausedVoices.clear();for(auto& loop:effectLoops)loop.second.voice->DestroyVoice();effectLoops.clear();}
void GameAudio::Suspend(){if(engine)engine->StopEngine();}
void GameAudio::Resume(){if(engine)engine->StartEngine();}
bool GameAudio::SetMusic(const std::wstring& filename,float fadeSeconds,double shift,bool restart) {
    if(filename==musicFile&&music&&!restart)return true;
    if(filename.empty()) {
        if(music){music->DestroyVoice();music=nullptr;}
        musicFile.clear();playback=MusicPlayback();playback.SetMuted(musicMuted);return true;
    }
    const auto sound=Load(filename);if(!sound)return false;
    const double length=double(sound->bytes.size()/sound->format.nBlockAlign)/sound->format.nSamplesPerSec;
    if(!playback.Start(length,shift,fadeSeconds))return false;
    musicFile=filename;SeekMusic();return music!=nullptr;
}
void GameAudio::SeekMusic() {
    if(music){music->DestroyVoice();music=nullptr;}
    const auto sound=Load(musicFile);if(!sound)return;
    const unsigned frames=unsigned(sound->bytes.size()/sound->format.nBlockAlign);
    const unsigned start=std::min(frames-1,unsigned(playback.Position()*sound->format.nSamplesPerSec));
    music=CreateVoice(*sound,true,start);
    if(music){music->SetVolume(playback.Gain());if(!musicMuted)music->Start();}
}
void GameAudio::FadeMusicOut(float seconds){playback.FadeOut(seconds);}
std::uint64_t GameAudio::MusicSamplesPlayed()const {
    XAUDIO2_VOICE_STATE state={};if(music)music->GetState(&state);return state.SamplesPlayed;
}
void GameAudio::FollowScene(MusicScene scene,std::uint64_t run,const std::wstring& folder,float dt) {
    if(director.Request(scene,run,musicMuted?0:playback.Position())&&director.FadeOutTime()>0)FadeMusicOut(director.FadeOutTime());
    if(director.Tick(dt)) {
        const auto next=director.Scene();
        if(next==MusicScene::Menu||next==MusicScene::Map||next==MusicScene::Story)
            SetMusic(folder+(next==MusicScene::Menu?L"menuMusic.wav":next==MusicScene::Map?L"stageMapMusic.wav":L"storyMusic.wav"),2,director.Shift(),true);
    }
}
void GameAudio::Update(float dt) {
    if(!std::isfinite(dt)||dt<=0)return;
    playback.Tick(dt);if(music)music->SetVolume(playback.Gain());
}
void GameAudio::SetMuted(bool muteMusic,bool muteSound) {
    if(musicMuted!=muteMusic) {
        musicMuted=muteMusic;
        playback.SetMuted(musicMuted);
        if(musicMuted){if(music)music->Stop();}
        else if(playback.Wanted()&&!musicFile.empty())SeekMusic();
    }
    if(soundMuted!=muteSound) {
        soundMuted=muteSound;
        if(soundMuted){for(auto voice:voices)voice->DestroyVoice();voices.clear();pausedVoices.clear();}
        for(auto& loop:effectLoops) {
            if(soundMuted)loop.second.voice->Stop();
            else if(!loop.second.paused)loop.second.voice->Start();
        }
    }
}
void GameAudio::PauseEffects(bool paused) {
    if(effectsPaused==paused)return;
    effectsPaused=paused;
    if(paused) {
        for(auto voice:voices){XAUDIO2_VOICE_STATE state={};voice->GetState(&state);if(state.BuffersQueued){voice->Stop();pausedVoices.push_back(voice);}}
        for(auto& loop:effectLoops){loop.second.voice->Stop();loop.second.paused=true;}
    } else {
        if(!soundMuted)for(auto voice:pausedVoices)voice->Start();
        pausedVoices.clear();
        for(auto& loop:effectLoops){loop.second.paused=false;if(!soundMuted)loop.second.voice->Start();}
    }
}
const GameAudio::Sound* GameAudio::Load(const std::wstring& file){
    auto it=sounds.find(file);
    if(it==sounds.end()){
        std::ifstream in(file,std::ios::binary);if(!in)return nullptr;
        char riff[12];in.read(riff,12);if(!in||std::memcmp(riff,"RIFF",4)||std::memcmp(riff+8,"WAVE",4))return nullptr;
        Sound sound={};bool haveFormat=false;
        while(in){char tag[4];unsigned int size=0;in.read(tag,4);in.read(reinterpret_cast<char*>(&size),4);if(!in||size>64*1024*1024)return nullptr;
            if(!std::memcmp(tag,"fmt ",4)){std::vector<char> format(size);in.read(format.data(),size);if(size<16||!in)return nullptr;std::memcpy(&sound.format,format.data(),std::min(size,static_cast<unsigned int>(sizeof(WAVEFORMATEX))));haveFormat=true;}
            else if(!std::memcmp(tag,"data",4)){sound.bytes.resize(size);in.read(reinterpret_cast<char*>(sound.bytes.data()),size);}
            else in.seekg(size,std::ios::cur);
            if(!in)return nullptr;
            if(size&1)in.seekg(1,std::ios::cur);
            if(haveFormat&&!sound.bytes.empty())break;
        }
        if(!haveFormat||sound.bytes.empty()||sound.format.wFormatTag!=WAVE_FORMAT_PCM||
            !sound.format.nBlockAlign||!sound.format.nSamplesPerSec||sound.bytes.size()%sound.format.nBlockAlign)return nullptr;
        it=sounds.insert(std::make_pair(file,std::move(sound))).first;
    }
    return &it->second;
}
IXAudio2SourceVoice* GameAudio::CreateVoice(const Sound& sound,bool loop,unsigned startFrame) {
    if(!engine||!mastering)return nullptr;
    IXAudio2SourceVoice* voice=nullptr;
    if(FAILED(engine->CreateSourceVoice(&voice,&sound.format,0,3.0f)))return nullptr;
    XAUDIO2_BUFFER buffer={};buffer.Flags=XAUDIO2_END_OF_STREAM;buffer.AudioBytes=static_cast<UINT32>(sound.bytes.size());buffer.pAudioData=sound.bytes.data();buffer.LoopCount=loop?XAUDIO2_LOOP_INFINITE:0;
    if(startFrame) {
        // Play the remaining tail once, then loop the complete original buffer.
        buffer.Flags=0;buffer.LoopCount=0;buffer.PlayBegin=startFrame;
        buffer.PlayLength=UINT32(sound.bytes.size()/sound.format.nBlockAlign)-startFrame;
        if(FAILED(voice->SubmitSourceBuffer(&buffer))){voice->DestroyVoice();return nullptr;}
        buffer.Flags=XAUDIO2_END_OF_STREAM;buffer.LoopCount=loop?XAUDIO2_LOOP_INFINITE:0;buffer.PlayBegin=buffer.PlayLength=0;
    }
    if(FAILED(voice->SubmitSourceBuffer(&buffer))){voice->DestroyVoice();return nullptr;}
    return voice;
}
void GameAudio::Play(const std::wstring& file,bool loop,float volume,float pitch){
    if(loop){SetMusic(file,0);return;}
    if(!engine||!mastering)return;
    if(!loop&&soundMuted)return;
    const auto sound=Load(file);if(!sound)return;
    if(!ReserveEffectVoice())return;
    auto voice=CreateVoice(*sound,loop);if(!voice)return;
    voice->SetVolume(.8f*std::max(0.0f,std::min(1.0f,volume)));
    if(FAILED(voice->SetFrequencyRatio(std::max(.05f,std::min(3.0f,pitch))))){voice->DestroyVoice();return;}
    if(loop){if(music)music->DestroyVoice();music=voice;}else voices.push_back(voice);
    voice->Start();
}
bool GameAudio::ReserveEffectVoice() {
    for(auto v=voices.begin();v!=voices.end();) {
        XAUDIO2_VOICE_STATE state={};(*v)->GetState(&state);
        if(!state.BuffersQueued) {
            pausedVoices.erase(std::remove(pausedVoices.begin(),pausedVoices.end(),*v),pausedVoices.end());
            (*v)->DestroyVoice();v=voices.erase(v);
        } else ++v;
    }
    // Original SoundController has 24 sources. If all are busy, reuse the
    // oldest non-looping source; looping effects are never stolen.
    if(EffectVoiceCount()<24)return true;
    if(voices.empty())return false;
    const auto oldest=voices.front();
    pausedVoices.erase(std::remove(pausedVoices.begin(),pausedVoices.end(),oldest),pausedVoices.end());
    oldest->DestroyVoice();voices.erase(voices.begin());return true;
}
void GameAudio::SetEffectLoop(unsigned id,const std::wstring& filename,float volume) {
    if(!engine||!mastering)return;
    auto found=effectLoops.find(id);
    if(found!=effectLoops.end()&&found->second.filename!=filename) {
        found->second.voice->DestroyVoice();effectLoops.erase(found);found=effectLoops.end();
    }
    if(found==effectLoops.end()) {
        const auto sound=Load(filename);if(!sound)return;
        if(!ReserveEffectVoice())return;
        auto voice=CreateVoice(*sound,true);if(!voice)return;
        EffectLoop effect;effect.voice=voice;effect.filename=filename;effect.paused=effectsPaused;
        found=effectLoops.insert(std::make_pair(id,effect)).first;
        voice->SetVolume(0);if(!soundMuted&&!effectsPaused)voice->Start();
    }
    found->second.volume=std::max(0.0f,std::min(1.0f,volume));
    found->second.voice->SetVolume(.8f*found->second.volume);
}
void GameAudio::KeepEffectLoops(const std::vector<unsigned>& ids) {
    for(auto it=effectLoops.begin();it!=effectLoops.end();) {
        if(std::find(ids.begin(),ids.end(),it->first)==ids.end()) {
            it->second.voice->DestroyVoice();it=effectLoops.erase(it);
        } else ++it;
    }
}
}
