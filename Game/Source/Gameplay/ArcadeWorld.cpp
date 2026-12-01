#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalActors.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
namespace {
template<class T> void RemapGrid(std::vector<T>& grid,int oldWidth,int oldHeight,
                               int left,int top,int columns,int rows,T empty) {
    std::vector<T> result(columns*rows,empty);
    for(int y=std::max(0,top);y<std::min(oldHeight,top+rows);++y)
        for(int x=std::max(0,left);x<std::min(oldWidth,left+columns);++x)
            result[(y-top)*columns+x-left]=grid[y*oldWidth+x];
    grid.swap(result);
}
template<class T,class P> void Remove(std::vector<T>& items,P test){items.erase(std::remove_if(items.begin(),items.end(),test),items.end());}
}
void GameSession::RelayoutArcadeGrid(int left,int top,int columns,int rows) {
    const int oldWidth=width,oldHeight=height,dx=-left,dy=-top;
    auto index=[&](int i) {
        if(i<0)return -1;
        const int x=i%oldWidth+dx,y=i/oldWidth+dy;
        return x>=0&&x<columns&&y>=0&&y<rows?y*columns+x:-1;
    };
    for(auto& link:portalLinks)link=index(link);
    for(auto& actor:actors){actor.x+=dx;actor.y+=dy;actor.rotorX+=dx;actor.rotorY+=dy;}
    for(auto& t:teeth){t.x+=dx;t.y+=dy;}
    for(auto& t:spikeTraps){t.x+=dx;t.y+=dy;}
    for(auto& ball:lightBalls) {
        ball.x+=dx;ball.y+=dy;ball.initialX+=dx;ball.initialY+=dy;ball.trigger=index(ball.trigger);
        for(auto& p:ball.route){p.x+=dx;p.y+=dy;}
    }
    for(auto& m:monkeys){m.x+=dx;m.y+=dy;}
    for(auto& r:rocks){r.x+=dx;r.y+=dy;}
    for(auto& p:platforms){p.x+=dx;p.y+=dy;}
    for(auto& s:snakes){s.originX+=dx;s.originY+=dy;s.trigger=index(s.trigger);for(auto& line:s.following){line.originX+=dx;line.originY+=dy;}}
    for(auto& r:rotors){r.x+=dx;r.y+=dy;for(auto& t:r.tiles)t.index=index(t.index);}
    for(auto& p:magnetPickups){p.x+=dx;p.y+=dy;}
    for(auto& e:playerEffects)if(!e.attached){e.x+=dx;e.y+=dy;}
    for(auto& glow:powerupGlows){glow.x+=dx;glow.y+=dy;}
    worldParticles.Translate(dx,dy);
    for(auto& t:playerTrails){t.x+=dx;t.y+=dy;}
    enteredCell=index(enteredCell);supportTimerCell=index(supportTimerCell);
    checkpoint.x+=dx;checkpoint.y+=dy;checkpoint.timer=index(checkpoint.timer);
    RemapGrid(cells,oldWidth,oldHeight,left,top,columns,rows,static_cast<unsigned char>(0));
    RemapGrid(rotorBackground,oldWidth,oldHeight,left,top,columns,rows,static_cast<unsigned char>(0));
    RemapGrid(rotorCells,oldWidth,oldHeight,left,top,columns,rows,-1);
    RemapGrid(portalLinks,oldWidth,oldHeight,left,top,columns,rows,-1);
    RemapGrid(timerWalls,oldWidth,oldHeight,left,top,columns,rows,0.0f);
    RemapGrid(bounces,oldWidth,oldHeight,left,top,columns,rows,0.0f);
    RemapGrid(monkeyTriggers,oldWidth,oldHeight,left,top,columns,rows,static_cast<unsigned char>(0));
    x+=dx;y+=dy;targetX+=dx;targetY+=dy;cameraX+=dx;cameraY+=dy;lavaY+=dy;
    wind.x+=dx;wind.y+=dy;
    bonusEoloY+=dy;
    arcadeLaneLeft+=dx;arcadeNextBottom+=dy;width=columns;height=rows;
    arcadeSnakeStart+=dy;
}
void GameSession::EnsureArcadeRect(int& col,int& row,int columns,int rows) {
    const int left=std::min(0,col),top=std::min(0,row);
    const int newWidth=std::max(width,col+columns)-left,newHeight=std::max(height,row+rows)-top;
    if(left||top||width!=newWidth||height!=newHeight)RelayoutArcadeGrid(left,top,newWidth,newHeight);
    col-=left;row-=top;
}
void GameSession::MergeArcadePiece(GameSession& piece,int col,int row) {
    const int rotorCount=int(rotors.size());
    auto index=[&](int n){return n<0?-1:(n/piece.width+row)*width+n%piece.width+col;};
    for(size_t n=0;n<piece.cells.size();++n) {
        const int at=index(int(n));cells[at]=piece.cells[n];rotorBackground[at]=piece.rotorBackground[n];
        rotorCells[at]=piece.rotorCells[n]<0?-1:piece.rotorCells[n]+rotorCount;
        portalLinks[at]=index(piece.portalLinks[n]);monkeyTriggers[at]=piece.monkeyTriggers[n];
        timerWalls[at]=piece.timerWalls[n];bounces[at]=piece.bounces[n];
    }
    for(auto a:piece.actors){a.x+=col;a.y+=row;a.rotorX+=col;a.rotorY+=row;if(a.rotor>=0)a.rotor+=rotorCount;actors.push_back(a);}
    for(auto t:piece.teeth){t.x+=col;t.y+=row;teeth.push_back(t);}
    for(auto t:piece.spikeTraps){t.x+=col;t.y+=row;spikeTraps.push_back(t);}
    for(auto b:piece.lightBalls){b.x+=col;b.y+=row;b.initialX+=col;b.initialY+=row;b.trigger=index(b.trigger);for(auto& p:b.route){p.x+=col;p.y+=row;}lightBalls.push_back(b);}
    for(auto p:piece.platforms){p.x+=col;p.y+=row;platforms.push_back(p);}
    for(auto s:piece.snakes){s.originX+=col;s.originY+=row;s.trigger=index(s.trigger);for(auto& line:s.following){line.originX+=col;line.originY+=row;}s.effectId=nextArcadeSnakeEffect++;snakes.push_back(s);}
    for(auto r:piece.rotors){r.x+=col;r.y+=row;for(auto& t:r.tiles)t.index=index(t.index);rotors.push_back(r);}
    dotsTotal+=piece.dotsTotal;
}
void GameSession::AddArcadeHall(int col,int row) {
    const int direction=col<arcadeLaneLeft+6?-1:1;
    int left=direction>0?col+1:col-114,top=row-1;
    EnsureArcadeRect(left,top,114,3);
    for(int x=left;x<left+114;++x) {
        cells[top*width+x]=cells[(top+2)*width+x]=3;cells[(top+1)*width+x]=0;
        rotorBackground[top*width+x]=rotorBackground[(top+2)*width+x]=3;
    }
}
void GameSession::CreateBonusZone(int col,int row) {
    if(!arcadeMode||bonusKind)return;
    const bool mirrored=col<arcadeLaneLeft+6;
    // Raw research maps can contain a door that was not streamed through the
    // section loader. Materialize its hall here as well; writing it is idempotent.
    const int oldWidth=width;AddArcadeHall(col,row);
    if(mirrored&&width!=oldWidth)col+=width-oldWidth;
    bonusKind=1+int(Random(2)); // both native ZoneBonusesSectionsCount entries > 0
    arcadeSchedule.snakeGenerating=false;arcadeSnakesRemaining=0;
    arcadeLaneLeft+=mirrored?-127:127;
    arcadeNextBottom=row+(bonusKind==1?3:6);
    arcadeSchedule.BeginBonus(bonusKind,mirrored);
    arcadeCameraAlign=true;arcadeCameraSpeed=1;arcadeZoneChanging=true;
    arcadeCameraOffset=0;
    arcadeLaneChanged=true;
    bonusRunSpeed=0;playerAnimation.SetRunning(bonusKind==1);playerAnimation.Change(PlayerPose::LongJump);
    if(bonusKind==1){bonusEoloY=row+.5f;bonusEoloAge=0;wind.Start(1,3*.12f,cameraX,bonusEoloY);}
    for(auto& trail:playerTrails)if(trail.attached)trail.maximum=2;
    for(auto& m:monkeys)if(m.phase)m.phase=2;else m.alive=false;
    for(auto& s:snakes)s.alive=false;
    lavaActive=false;lavaInverted=true;sounds.push_back(L"newZoneStartAudio");
    AppendArcadeSection();
}
void GameSession::ExitBonusZone(int col,int row) {
    const int radius=bonusKind==1?1:0;
    for(int x=arcadeLaneLeft+6-radius;x<=arcadeLaneLeft+6+radius;++x)if(x>=0&&x<width)cells[row*width+x]=3;
    for(int x=arcadeLaneLeft;x<arcadeLaneLeft+13;++x)if(x>=0&&x<width&&cells[row*width+x]==43)cells[row*width+x]=0;
    bonusKind=0;bonusRunSpeed=0;playerAnimation.SetRunning(false);
    wind.Stop();
    AddPlayerEffect(PlayerEffectKind::Jump,x,y,true);DetachPlayerTrail();
    x=targetX=float(col);y=targetY=float(row-1);directionX=0;directionY=-1;moving=true;
    playerAnimation.Launch(0,-1);StartPlayerTrail();enteredCell=-1;skipMovementTime=FixedStep();
    arcadeSchedule.EndBonus();lavaActive=true;lavaY=std::max(lavaY,y+10.5f);
}
void GameSession::TickBonusRun() {
    if(bonusKind!=1||bonusRunSpeed<=0||state!=State::Playing)return;
    const float oldX=x,oldY=y,step=bonusRunSpeed/.12f*FixedStep();
    y-=step;targetY-=step;
    CheckActorContact(oldX,oldY,x,y);CheckTeethContact(oldX,oldY,x,y);CheckSpikeContact(oldX,oldY,x,y);
    CheckLightContact(oldX,oldY,x,y);CheckMonkeyContact(oldX,oldY,x,y);CheckSnakeContact(oldX,oldY,x,y);
    if(state==State::Playing)EnterCell(int(std::round(x)),int(std::round(y)));
}
void GameSession::TickArcadeCamera() {
    const float center=float(arcadeLaneLeft+6);
    if(arcadeCameraAlign) {
        arcadeCameraSpeed=std::min(20.0f,arcadeCameraSpeed+FixedStep()*10);
        const float step=arcadeCameraSpeed/.12f*FixedStep();
        if(std::abs(center-cameraX)<=step){cameraX=center;arcadeCameraAlign=false;}
        else cameraX+=cameraX<center?step:-step;
    } else cameraX+=(center-cameraX)*FixedStep()*20;
    if(bonusRunSpeed>0) {
        arcadeCameraOffset=std::min(.6f,arcadeCameraOffset+FixedStep());
        cameraY=y-arcadeCameraOffset/.12f;
    } else {
        arcadeCameraOffset=std::max(0.0f,arcadeCameraOffset-FixedStep()*2);
        arcadeCameraLerp=std::min(1.0f,arcadeCameraLerp+FixedStep());
        cameraY+=(y-cameraY)*(.15f+.85f*arcadeCameraLerp*arcadeCameraLerp);
    }
}
void GameSession::TrimArcadeColumns() {
    if(!arcadeLaneChanged||width<=13||arcadeCameraAlign||std::abs(cameraX-arcadeLaneLeft-6)>.5f||x<arcadeLaneLeft||x>=arcadeLaneLeft+13)return;
    const int left=arcadeLaneLeft,right=left+13;
    auto outside=[&](float x){return x<left||x>=right;};
    std::vector<int> rotorMap(rotors.size(),-1),platformMap(platforms.size(),-1);
    std::vector<Rotor> keptRotors;std::vector<MovingPlatform> keptPlatforms;
    for(size_t n=0;n<rotors.size();++n)if(!outside(float(rotors[n].x))){rotorMap[n]=int(keptRotors.size());keptRotors.push_back(rotors[n]);}
    for(size_t n=0;n<platforms.size();++n)if(!outside(platforms[n].x)){platformMap[n]=int(keptPlatforms.size());keptPlatforms.push_back(platforms[n]);}
    for(auto& a:actors)if(a.rotor>=0){a.rotor=rotorMap[a.rotor];if(a.rotor<0)a.alive=false;}
    Remove(playerEffects,[&](PlayerEffect& effect){
        if(effect.rotor<0)return false;
        effect.rotor=effect.rotor<int(rotorMap.size())?rotorMap[effect.rotor]:-1;
        return effect.rotor<0;
    });
    if(attachedRotor>=0)attachedRotor=rotorMap[attachedRotor];if(attachedPlatform>=0)attachedPlatform=platformMap[attachedPlatform];
    if(checkpoint.rotor>=0)checkpoint.rotor=rotorMap[checkpoint.rotor];
    if(checkpoint.platform>=0)checkpoint.platform=platformMap[checkpoint.platform];
    if(outside(checkpoint.x))checkpoint.valid=false;
    for(auto& owner:rotorCells)if(owner>=0)owner=rotorMap[owner];
    rotors.swap(keptRotors);platforms.swap(keptPlatforms);
    Remove(actors,[&](const Actor& a){return !a.alive||outside(a.x);});
    Remove(teeth,[&](const Teeth& t){return outside(float(t.x));});
    Remove(spikeTraps,[&](const SpikeTrap& t){return outside(float(t.x));});
    Remove(lightBalls,[&](const LightBall& b){return outside(b.x);});
    Remove(monkeys,[&](const Monkey& m){return outside(m.x);});Remove(rocks,[&](const Rock& r){return outside(r.x);});
    Remove(snakes,[&](const Snake& s){return outside(float(s.originX));});
    Remove(magnetPickups,[&](const MagnetPickup& p){return outside(p.x);});
    Remove(playerEffects,[&](const PlayerEffect& e){return !e.attached&&outside(e.x);});
    Remove(powerupGlows,[&](const PowerupGlow& glow){return outside(glow.x);});
    worldParticles.Trim(float(left),float(left+12),float(height));
    Remove(playerTrails,[&](const PlayerTrail& t){return !t.attached&&outside(t.x);});
    for(size_t n=0;n<cells.size();++n)if(outside(float(n%width))&&cells[n]>=145&&cells[n]<=148){ResetArcadePowerupTimer();break;}
    RelayoutArcadeGrid(left,0,13,height);arcadeLaneChanged=false;
}
}
