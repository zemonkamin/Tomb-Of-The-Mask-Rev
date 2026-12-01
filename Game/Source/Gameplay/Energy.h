#pragma once
#include <algorithm>
#include <cstdint>
namespace Tomb {
// DataManager energyCount/energyCooldown: whole cooldowns shift the saved timestamp.
class Energy {
public:
    int count=5,maximum=5,cooldown=1800,refillCost=1000;
    bool unlimited=false;
    std::int64_t timestamp=0,now=0;
    void AdvanceTo(std::int64_t seconds) {
        if(seconds<=0)return;
        now=seconds;if(!timestamp)timestamp=now;
        if(unlimited){count=std::max(count,maximum);return;}
        if(count>=maximum||cooldown<=0||now<=timestamp)return;
        const auto gained=(now-timestamp)/cooldown;
        if(gained>0){count=int(std::min<std::int64_t>(maximum,std::int64_t(count)+gained));timestamp+=gained*cooldown;}
    }
    void SetCount(int value) {
        if(value<count&&count==maximum)timestamp=now;
        count=std::max(0,value);
    }
    int Remaining() const {
        if(unlimited||count>=maximum||cooldown<=0)return 0;
        return int(std::max<std::int64_t>(0,cooldown-std::max<std::int64_t>(0,now-timestamp)));
    }
    bool Spend() {if(unlimited)return true;if(count<1)return false;SetCount(count-1);return true;}
    bool Refill(int& coins) {
        if(count>=maximum||coins<refillCost||refillCost<0)return false;
        coins-=refillCost;SetCount(maximum);return true;
    }
};
}
