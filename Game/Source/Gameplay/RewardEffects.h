#pragma once
#include <vector>
#include <cstdint>
namespace Tomb {
struct RewardStar {
    float x,y,age;
    unsigned kind;
    RewardStar(float px,float py,unsigned type):x(px),y(py),age(0),kind(type){}
};
class RewardEffects {
public:
    void Reset();
    void Start(bool openBox,unsigned seed=1,float openingDelay=.2f);
    void StartLevel(unsigned seed=1);
    // Returns true once, at the opening effect's original sound cue.
    bool Tick(float dt);
    int UnlockFrame() const;
    bool active=false;
    float elapsed=0;
    std::vector<RewardStar> stars;
private:
    bool box=false,unlockPlayed=false;
    bool levelEmitter=false;
    float accumulator=0,timeout=.05f;
    float unlockDelay=.2f;
    std::uint32_t random=1;
    unsigned Random(unsigned range);
    void Emit();
};
}
