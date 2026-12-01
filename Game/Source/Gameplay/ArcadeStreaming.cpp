#include "Gameplay/GameSession.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
namespace {
template<class T,class P> void EraseIf(std::vector<T>& items,P predicate) {
    items.erase(std::remove_if(items.begin(),items.end(),predicate),items.end());
}
}
void GameSession::TrimArcadeTail() {
    // Keep a conservative 48-tile margin behind both camera and player. This
    // changes storage only; live coordinates and retained grid indices stay put.
    const int boundary=int(std::ceil(std::max(y,cameraY)))+48;
    if(height<=boundary)return;
    int keep=boundary;
    std::vector<int> rotorMap(rotors.size(),-1),platformMap(platforms.size(),-1);
    std::vector<Rotor> keptRotors;std::vector<MovingPlatform> keptPlatforms;
    for(size_t n=0;n<rotors.size();++n) {
        const auto& rotor=rotors[n];bool retain=rotor.y<boundary;int radius=0;
        for(const auto& tile:rotor.tiles) {
            if(tile.index/width<boundary)retain=true;
            radius=std::max(radius,std::abs(tile.index%width-rotor.x)+std::abs(tile.index/width-rotor.y));
        }
        if(retain) {
            rotorMap[n]=int(keptRotors.size());keptRotors.push_back(rotor);
            keep=std::max(keep,rotor.y+radius+2);
        } else {
            for(const auto& tile:rotor.tiles)if(tile.index>=0&&tile.index<int(cells.size()))cells[tile.index]=rotorBackground[tile.index];
            const int center=rotor.y*width+rotor.x;if(center>=0&&center<int(cells.size()))cells[center]=rotorBackground[center]=0;
        }
    }
    for(size_t n=0;n<platforms.size();++n) {
        const auto& platform=platforms[n];bool retain=false;float bottom=platform.y;
        for(const auto& brick:platform.bricks){if(platform.y+brick.y<boundary)retain=true;bottom=std::max(bottom,platform.y+brick.y);}
        if(retain){platformMap[n]=int(keptPlatforms.size());keptPlatforms.push_back(platform);keep=std::max(keep,int(std::ceil(bottom))+2);}
    }
    keep=std::min(keep,height);const int count=keep*width;
    if(std::any_of(cells.begin()+count,cells.end(),[](unsigned char t){return t>=145&&t<=148;}))ResetArcadePowerupTimer();
    for(auto& actor:actors)if(actor.rotor>=0) {
        actor.rotor=actor.rotor<int(rotorMap.size())?rotorMap[actor.rotor]:-1;
        if(actor.rotor<0)actor.alive=false;
    }
    EraseIf(playerEffects,[&](PlayerEffect& effect){
        if(effect.rotor<0)return false;
        effect.rotor=effect.rotor<int(rotorMap.size())?rotorMap[effect.rotor]:-1;
        return effect.rotor<0;
    });
    if(attachedRotor>=0)attachedRotor=attachedRotor<int(rotorMap.size())?rotorMap[attachedRotor]:-1;
    if(attachedPlatform>=0)attachedPlatform=attachedPlatform<int(platformMap.size())?platformMap[attachedPlatform]:-1;
    if(checkpoint.rotor>=0)checkpoint.rotor=checkpoint.rotor<int(rotorMap.size())?rotorMap[checkpoint.rotor]:-1;
    if(checkpoint.platform>=0)checkpoint.platform=checkpoint.platform<int(platformMap.size())?platformMap[checkpoint.platform]:-1;
    if(checkpoint.y>=keep)checkpoint.valid=false;
    for(auto& owner:rotorCells)if(owner>=0)owner=owner<int(rotorMap.size())?rotorMap[owner]:-1;
    rotors.swap(keptRotors);platforms.swap(keptPlatforms);
    EraseIf(actors,[&](const Actor& a){return !a.alive||(a.rotor<0&&a.y>=boundary);});
    EraseIf(teeth,[&](const Teeth& t){return !t.alive||t.y>=boundary;});
    EraseIf(spikeTraps,[&](const SpikeTrap& t){return t.y>=boundary;});
    EraseIf(lightBalls,[&](const LightBall& b){return !b.alive||b.y>=boundary;});
    for(auto& b:lightBalls)if(b.trigger>=count)b.trigger=-1;
    EraseIf(monkeys,[&](const Monkey& m){return !m.alive||m.y>=boundary;});
    EraseIf(rocks,[&](const Rock& r){return !r.alive||r.y>=boundary;});
    EraseIf(snakes,[&](const Snake& s){return !s.alive||s.originY>=boundary;});
    EraseIf(magnetPickups,[&](const MagnetPickup& p){return p.y>=boundary;});
    EraseIf(playerEffects,[&](const PlayerEffect& e){return !e.attached&&e.y>=boundary;});
    EraseIf(powerupGlows,[&](const PowerupGlow& glow){return glow.y>=boundary;});
    worldParticles.Trim(-100000,100000,float(boundary));
    EraseIf(playerTrails,[&](const PlayerTrail& trail){return !trail.attached&&trail.y>=boundary;});
    for(auto& link:portalLinks)if(link>=count)link=-1;
    if(enteredCell>=count)enteredCell=-1;if(supportTimerCell>=count)supportTimerCell=-1;
    cells.resize(count);rotorBackground.resize(count);rotorCells.resize(count);portalLinks.resize(count);
    timerWalls.resize(count);bounces.resize(count);monkeyTriggers.resize(count);
    arcadeTrimmedRows+=height-keep;height=keep;
}
}
