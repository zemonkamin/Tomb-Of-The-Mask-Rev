#include "Gameplay/Missions.h"
#include "Gameplay/OriginalMissions.h"
#include "Gameplay/GameSession.h"
#include <algorithm>
#include <limits>
#include <sstream>
#include <vector>
namespace Tomb {
Missions::Missions(){for(int i=0;i<3;++i)active[i]={i,0,0};}
MissionInfo Missions::Info(int slot) const {
    MissionInfo result;if(slot<0||slot>=3)return result;
    const auto& e=active[slot];result.type=e.type;result.index=e.index;result.current=e.current;
    result.target=OriginalMissions::Targets[e.type][e.index];
    result.subtype=OriginalMissions::Subtypes[e.type];result.reward=OriginalMissions::Rewards[e.index];return result;
}
void Missions::Increment(int type,int amount) {
    if(amount<0)return;
    for(int i=0;i<3;++i) {
        const auto info=Info(i);
        if(info.type!=type||(info.subtype!=0&&info.Ready()))continue;
        active[i].current=int(std::min<std::int64_t>(std::numeric_limits<int>::max(),std::int64_t(info.current)+amount));
    }
}
void Missions::ResetOneRun(){for(int i=0;i<3;++i)if(Info(i).subtype!=0&&!Info(i).Ready())active[i].current=0;}
int Missions::ReadyCount() const {int count=0;for(int i=0;i<3;++i)if(Info(i).Ready())++count;return count;}
int Missions::Claim(int slot,unsigned random) {
    if(slot<0||slot>=3||!Info(slot).Ready())return 0;
    const auto info=Info(slot);completed|=std::uint64_t(1)<<(info.type*7+info.index);
    std::vector<Entry> candidates;
    // RegenerateMission searches the first unfinished tier across all eight
    // types, excluding every type currently displayed (including this slot).
    for(int tier=0;tier<7&&candidates.empty();++tier)for(int type=0;type<8;++type) {
        if(tier>=OriginalMissions::Counts[type]||(completed&(std::uint64_t(1)<<(type*7+tier))))continue;
        bool shown=false;for(const auto& e:active)if(e.type==type)shown=true;
        if(!shown)candidates.push_back({type,tier,0});
    }
    if(candidates.empty())for(int type:OriginalMissions::Repeat) {
        bool shown=false;for(const auto& e:active)if(e.type==type)shown=true;
        if(!shown)candidates.push_back({type,OriginalMissions::Counts[type]-1,0});
    }
    if(candidates.empty())return 0;
    active[slot]=candidates[random%candidates.size()];return info.reward;
}
std::wstring Missions::Serialize() const {
    std::wostringstream out;out<<1<<L' '<<completed;
    for(const auto& e:active)out<<L' '<<e.type<<L' '<<e.index<<L' '<<e.current;
    return out.str();
}
bool Missions::Restore(const std::wstring& value) {
    std::wistringstream in(value);int version=0;Missions restored;
    if(!(in>>version>>restored.completed)||version!=1)return false;
    std::uint64_t valid=0;for(int t=0;t<8;++t)for(int i=0;i<OriginalMissions::Counts[t];++i)valid|=std::uint64_t(1)<<(t*7+i);
    if(restored.completed&~valid)return false;
    unsigned types=0;
    for(auto& e:restored.active) {
        if(!(in>>e.type>>e.index>>e.current)||e.type<0||e.type>=8||e.index<0||e.index>=OriginalMissions::Counts[e.type]||e.current<0)return false;
        if(types&(1U<<e.type))return false;types|=1U<<e.type;
    }
    in>>std::ws;if(!in.eof())return false;
    *this=restored;return true;
}
void GameSession::OpenMissions() {
    if(state!=State::StageMap&&state!=State::ArcadeMenu&&state!=State::Complete&&state!=State::Dead)return;
    SettleMissions();missions.ResetOneRun();missionsPopup=true;
    missionUi.Open(introductionStage==10||introductionStage==11);
    if(introductionStage==10)introductionStage=11;
}
bool GameSession::ClaimMission(int slot) {
    if(!missionsPopup||!missionUi.Ready()||slot<0||slot>=3||!missions.Info(slot).Ready())return false;
    const auto previous=missions.Info(slot);
    const int reward=missions.Claim(slot,Random(0xffffffffU));if(reward<=0)return false;
    coins=int(std::min<std::int64_t>(std::numeric_limits<int>::max(),std::int64_t(coins)+reward));
    if(introductionStage==11&&slot==0)introductionStage=12;
    missionUi.Change(slot,previous,introductionStage==12);
    sounds.push_back(L"uiBuy");return true;
}
void GameSession::SettleMissions() {
    if(!missionAttempt||tutorialMode)return;
    missions.Increment(2,std::max(0,dotsCollected-settledMissionDots));
    missions.Increment(3,std::max(0,stars-settledMissionStars));
    if(arcadeMode)missions.Increment(6,std::max(0,score-settledMissionScore));
    settledMissionDots=std::max(settledMissionDots,dotsCollected);
    settledMissionStars=std::max(settledMissionStars,stars);
    settledMissionScore=std::max(settledMissionScore,score);
    if(!arcadeMode&&state==State::Complete&&!missionStageSaved) {
        missions.Increment(0,stage);if(revivesUsed==0)missions.Increment(4,stage);
        if(dotsCollected==dotsTotal)missions.Increment(5,1);
        missionStageSaved=true;
    }
}
}
