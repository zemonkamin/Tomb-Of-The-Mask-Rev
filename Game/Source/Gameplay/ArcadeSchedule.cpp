#include "Gameplay/ArcadeSchedule.h"
#include "Gameplay/OriginalArcade.h"
#include <algorithm>
namespace Tomb {
unsigned ArcadeSchedule::Random(unsigned maximum) {
    random^=random<<13;random^=random>>17;random^=random<<5;return maximum?random%maximum:0;
}
float ArcadeSchedule::Cooldown(int feature) {
    const auto& values=OriginalArcade::Cooldowns[feature][std::min(6,zone)];
    return values[0]+Random(1000000)*.000001f*values[1];
}
void ArcadeSchedule::Reset(std::uint32_t seed) {
    random=seed?seed:1;zone=count=0;limit=10;
    order.assign(15,std::vector<int>());
    for(int kind=0;kind<15;++kind)for(int n=0;n<OriginalArcade::SectionCounts[kind];++n)order[kind].push_back(n);
    cooldowns.assign(3,0);pending.assign(3,false);monkeyCooldown=snakeCooldown=0;snakeGenerating=false;SetZone(0);
    bonusKind=bonusCount=bonusLimit=0;bonusPending=false;bonusScale=1;bonusesRemaining=2;
    bonusCooldown=40+Random(1000000)*.00002f;
}
void ArcadeSchedule::SetZone(int index) {
    zone=std::max(0,index);types.assign({1,2,3,4,5,8});
    // Metadata constant at 0x3cc820: 02 03 04 05. Fisher-Yates matches SetZoneIndex.
    for(unsigned n=1;n<5;++n)std::swap(types[n],types[n+Random(5-n)]);
    const unsigned feature=zone>=2?3:Random(3);
    const bool platformsAllowed=feature==3||feature==1;
    if(monkeyCooldown<=0&&(feature==3||feature==0))monkeyCooldown=Cooldown(3);
    if(snakeCooldown<=0&&(feature==3||feature==2))snakeCooldown=Cooldown(4);
    if(cooldowns[0]<=0&&platformsAllowed)cooldowns[0]=Cooldown(0);
    for(int feature=1;feature<3;++feature)if(cooldowns[feature]==0)cooldowns[feature]=Cooldown(feature);
}
bool ArcadeSchedule::TickMonkeys(float seconds,bool enabled) {
    if(!enabled||count>=limit||monkeyCooldown<=0)return false;
    monkeyCooldown-=seconds;
    if(monkeyCooldown>0)return false;
    monkeyCooldown=Cooldown(3);return true;
}
bool ArcadeSchedule::TickSnakeTimer(float seconds,bool enabled) {
    if(!enabled||snakeGenerating||snakeCooldown<=0)return false;
    snakeCooldown-=seconds;
    if(snakeCooldown>0)return false;
    snakeGenerating=true;return true;
}
void ArcadeSchedule::ResetSnakeTimer(){snakeGenerating=false;snakeCooldown=Cooldown(4);}
void ArcadeSchedule::Tick(float seconds,bool active) {
    if(!active)return;
    if(bonusesRemaining>0&&bonusCooldown>0){bonusCooldown-=seconds;if(bonusCooldown<=0)bonusPending=true;}
    for(int feature=0;feature<3;++feature)if(cooldowns[feature]>0) {
        cooldowns[feature]-=seconds;if(cooldowns[feature]<=0)pending[feature]=true;
    }
}
ArcadePlan ArcadeSchedule::Pick(int kind,int minimum,float recent,bool mirrored) {
    auto& bag=order[kind];
    const int maximum=int(bag.size())-int(bag.size()*recent);
    const int slot=minimum+int(Random(unsigned(std::max(1,maximum-minimum))));
    const int index=bag[std::min(slot,int(bag.size())-1)];
    bag.erase(bag.begin()+std::min(slot,int(bag.size())-1));bag.push_back(index);
    return ArcadePlan(kind,index,mirrored);
}
ArcadePlan ArcadeSchedule::Next() {
    if(bonusKind) {
        const int kind=bonusKind==1?11:14;ArcadePlan bonus;
        if(bonusCount==0)bonus=ArcadePlan(kind,0,bonusMirrored);
        else if(bonusCount==bonusLimit)bonus=ArcadePlan(kind,1);
        else if(kind==11&&(bonusCount==1||bonusCount==bonusLimit-1))bonus=ArcadePlan(11,2);
        else bonus=Pick(kind,kind==11?3:2,.5f,Random(2)==0);
        if(++bonusCount>bonusLimit){bonusKind=0;if(count>=limit-1)count=limit-2;}
        return bonus;
    }
    ArcadePlan plan;
    if(count==0)plan=Pick(0,2,0,Random(1000000)>500000);
    else if(count<limit) {
        const bool flip=Random(1000000)>500000;int feature=-1;
        for(int n=0;n<3;++n)if(pending[n]){feature=n;break;}
        if(snakeGenerating)plan=Pick(12,0,.3f,flip);
        else if(feature>=0) {
            const int kinds[]={6,7,9};pending[feature]=false;cooldowns[feature]=Cooldown(feature);
            plan=Pick(kinds[feature],0,.3f,flip);
        } else if(bonusPending&&count>=4&&count<limit-3) {
            bonusPending=false;plan=Pick(10,0,.2f,flip);
        } else {
            const auto& weights=OriginalArcade::ZoneWeights[std::min(6,zone)];int total=0;
            for(int weight:weights)total+=weight;
            int roll=int(Random(total)),kind=types[0];
            for(int n=0;n<6;++n){roll-=weights[n];if(roll<0){kind=types[n];break;}}
            plan=Pick(kind,0,.3f,flip);plan.removeEnemies=Random(10)==0;
        }
    } else if(count==limit)plan=ArcadePlan(0,1,Random(2)==0);
    // AddGameSection ends the boundary/padding block at limit+20, then starts
    // the next zone using its current index (which changes on crossing GID 43).
    if(++count>=limit+20){count=0;limit=10+2*zone;}
    return plan;
}
void ArcadeSchedule::BeginBonus(int kind,bool mirrored) {
    bonusKind=kind==2?2:1;bonusCount=0;bonusLimit=OriginalArcade::BonusSectionCounts[bonusKind-1];bonusMirrored=mirrored;
}
void ArcadeSchedule::EndBonus() {
    if(bonusesRemaining>0)--bonusesRemaining;
    bonusCooldown=bonusesRemaining>0?(40+Random(1000000)*.00002f)*bonusScale:0;
}
void MirrorArcadeTiles(std::vector<unsigned char>& cells,int width,int height) {
    for(int row=0;row<height;++row)std::reverse(cells.begin()+row*width,cells.begin()+(row+1)*width);
    for(auto& tile:cells)switch(tile) {
        case 56:tile=57;break;case 57:tile=56;break;case 68:tile=69;break;case 69:tile=68;break;
        case 73:tile=74;break;case 74:tile=73;break;case 76:tile=77;break;case 77:tile=76;break;
        case 78:tile=79;break;case 79:tile=78;break;case 113:tile=115;break;case 115:tile=113;break;
    }
}
void RemoveArcadeEnemies(std::vector<unsigned char>& cells,int width,int height) {
    // RemoveEnemies also writes each copied row backwards, independently of
    // InvertSectionLines. The surviving bounce/platform GIDs are not swapped.
    for(int row=0;row<height;++row)std::reverse(cells.begin()+row*width,cells.begin()+(row+1)*width);
    for(auto& tile:cells) {
        const unsigned bit=unsigned(tile)-73;
        if(bit<30) {
            const unsigned mask=1U<<bit;
            if(mask&0x23001003U)tile=3;
            else if(mask&(0x18U|0x18000U))tile=0;
        } else if(tile==8)tile=3;
    }
}
}
