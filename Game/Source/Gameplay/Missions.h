#pragma once
#include <string>
#include <cstdint>
namespace Tomb {
struct MissionInfo {
    int type=0,index=0,current=0,target=0,reward=0,subtype=0;
    bool Ready() const {return subtype==2?current==target:current>=target;}
};
class Missions {
public:
    Missions();
    MissionInfo Info(int slot) const;
    void Increment(int type,int amount);
    void ResetOneRun();
    int ReadyCount() const;
    // The caller supplies the selected candidate, preserving its game RNG.
    int Claim(int slot,unsigned random);
    std::wstring Serialize() const;
    bool Restore(const std::wstring& value);
private:
    struct Entry {int type,index,current;};
    Entry active[3];
    std::uint64_t completed=0;
};
}
