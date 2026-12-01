#pragma once
#include <vector>
#include <cstdint>
namespace Tomb {
struct ArcadePlan {
    int type,index;bool mirrored,removeEnemies;
    ArcadePlan(int t=0,int i=0,bool flip=false,bool remove=false):type(t),index(i),mirrored(flip),removeEnemies(remove){}
};
// CalculateNextGameSection / GetRandomSectionIndexOfType, normal-zone branch.
class ArcadeSchedule {
public:
    void Reset(std::uint32_t seed);
    void SetZone(int index);
    void Tick(float seconds,bool active);
    ArcadePlan Next();
    void BeginBonus(int kind,bool mirrored);
    void EndBonus();
    bool TickMonkeys(float seconds,bool enabled);
    float monkeyCooldown=0;
    bool TickSnakeTimer(float seconds,bool enabled);
    void ResetSnakeTimer();
    bool snakeGenerating=false;
    float snakeCooldown=0;
    int GeneratingBonus() const {return bonusKind;}
    bool bonusPending=false;
    float bonusCooldown=40,bonusScale=1;
    int bonusesRemaining=2;
    int Zone() const {return zone;}
    int Count() const {return count;}
    int Limit() const {return limit;}
    const std::vector<int>& Order(int type) const {return order[type];}
    std::vector<float> cooldowns;
    std::vector<bool> pending;
private:
    unsigned Random(unsigned maximum);
    float Cooldown(int feature);
    ArcadePlan Pick(int type,int minimum,float recent,bool mirrored);
    std::uint32_t random=1;
    int zone=0,count=0,limit=10;
    int bonusKind=0,bonusCount=0,bonusLimit=0;
    bool bonusMirrored=false;
    std::vector<int> types;
    std::vector<std::vector<int>> order;
};
void MirrorArcadeTiles(std::vector<unsigned char>& cells,int width,int height);
void RemoveArcadeEnemies(std::vector<unsigned char>& cells,int width,int height);
}
