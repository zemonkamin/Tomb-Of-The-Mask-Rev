#include "Gameplay/GameSession.h"
#include "Gameplay/TileRules.h"
#include "Gameplay/OriginalActors.h"
#include <queue>
#include <algorithm>
#include <cmath>
namespace Tomb {
namespace {
bool RotorChild(unsigned char t) {
    switch(t) {
    case 3:case 8:case 49:case 50:case 51:case 52:case 53:case 54:
    case 56:case 57:case 61:case 62:case 63:case 64:case 65:case 66:
    case 68:case 69:case 73:case 74:case 85:case 97:return true;
    default:return false;
    }
}
bool SolidRotorTile(unsigned char t){return t==3||t==8||t==73||t==74||t==85||t==97;}
unsigned char TurnTile(unsigned char t,int direction) {
    ActorKind kind;int dx=0,dy=0;
    if(ActorDirection(t,kind,dx,dy)&&kind==ActorKind::Cannon) {
        const int nx=-direction*dy,ny=direction*dx;
        return nx>0?74:nx<0?73:ny>0?97:85;
    }
    if(t==56||t==57||t==68||t==69) {
        const int x=t==56||t==68?1:-1,y=t==56||t==57?1:-1;
        const int nx=-direction*y,ny=direction*x;
        return ny>0?(nx>0?56:57):(nx>0?68:69);
    }
    return t;
}
}
int GameSession::CellRotor(int index) const {
    return index>=0&&index<int(rotorCells.size())?rotorCells[index]:-1;
}
void GameSession::InitializeRotors() {
    rotors.clear();rotorCells.assign(cells.size(),-1);attachedRotor=-1;rotorTimer=1.5f;
    // CountRotorParts floods only the filtered original tile list.
    for(int row=height-1;row>=0;--row)for(int col=0;col<width;++col) {
        const auto tile=Tile(col,row);if(tile!=109&&tile!=110)continue;
        Rotor rotor;rotor.x=col;rotor.y=row;rotor.direction=tile==109?1:-1;
        std::queue<int> pending;pending.push(row*width+col);
        const int owner=int(rotors.size());rotorCells[row*width+col]=owner;
        while(!pending.empty()) {
            const int at=pending.front();pending.pop();const int x=at%width,y=at/width;
            const int dx[4]={-1,1,0,0},dy[4]={0,0,-1,1};
            for(int d=0;d<4;++d) {
                const int nx=x+dx[d],ny=y+dy[d],index=ny*width+nx;
                if(nx<0||ny<0||nx>=width||ny>=height||rotorCells[index]>=0||!RotorChild(cells[index]))continue;
                rotorCells[index]=owner;rotor.tiles.push_back(RotorTile{index,cells[index]});pending.push(index);
            }
        }
        rotors.push_back(rotor);
    }
    for(auto& actor:actors)if(actor.kind==ActorKind::Cannon) {
        const int index=int(std::round(actor.y))*width+int(std::round(actor.x));
        actor.rotor=CellRotor(index);actor.rotorX=actor.x;actor.rotorY=actor.y;
    }
    rotorBackground=cells;
    for(const auto& rotor:rotors)for(const auto& tile:rotor.tiles)rotorBackground[tile.index]=0;
}
bool GameSession::RotatingSolid(float px,float py) const {
    for(const auto& rotor:rotors)if(rotor.rotating) {
        float lx=0,ly=0;rotor.Transform(px,py,lx,ly,-rotor.Angle());
        for(const auto& tile:rotor.tiles)if(SolidRotorTile(tile.type)&&
            std::abs(lx-tile.index%width)<.5f&&std::abs(ly-tile.index/width)<.5f)return true;
    }
    return false;
}
void GameSession::RebuildPortalLinks() {
    portalLinks.assign(cells.size(),-1);int ends[7][2];for(auto& group:ends)group[0]=group[1]=-1;
    for(int row=height-1;row>=0;--row)for(int col=0;col<width;++col) {
        const int i=row*width+col,g=PortalGroup(cells[i]);
        if(g>=0)ends[g][ends[g][0]<0?0:1]=i;
    }
    for(auto& group:ends)if(group[0]>=0&&group[1]>=0){portalLinks[group[0]]=group[1];portalLinks[group[1]]=group[0];}
}
void GameSession::CheckRotorLanding(float ax,float ay,float bx,float by) {
    if(!moving||state!=State::Playing)return;
    // During the 0.12-second animation, test in the rotor's current local frame.
    for(size_t i=0;i<rotors.size()&&moving;++i) {
        const auto& rotor=rotors[i];if(!rotor.rotating)continue;
        float lx=0,ly=0;rotor.Transform(bx,by,lx,ly,-rotor.Angle());
        for(const auto& tile:rotor.tiles)if(SolidRotorTile(tile.type)) {
            const float dx=lx-tile.index%width,dy=ly-tile.index/width;
            if(std::abs(dx)>=1||std::abs(dy)>=1)continue;
            if(tile.type==8){float px=0,py=0;rotor.Transform(float(tile.index%width),float(tile.index/width),px,py,rotor.Angle());DamageByObstacle(px,py);return;}
            float landingRotation=0;
            if(std::abs(dx)>std::abs(dy)) {
                lx=tile.index%width+(dx<0?-1.0f:1.0f);
                landingRotation=(dx<0?90.0f:-90.0f)-180-rotor.Angle();
            } else {
                ly=tile.index/width+(dy<0?-1.0f:1.0f);
                landingRotation=(dy<0?0.0f:180.0f)-180-rotor.Angle();
            }
            float targetX=0,targetY=0;rotor.Transform(lx,ly,targetX,targetY,rotor.Angle());
            CorrectPlayerTrail(targetX,targetY);x=targetX;y=targetY;DetachPlayerTrail();
            playerAnimation.rotation=landingRotation;
            playerAnimation.scaleX=float(rotor.direction);
            Stop();attachedPlatform=-1;attachedRotor=int(i);sounds.push_back(L"landAudio");SaveLightCheckpoint();break;
        }
    }
}
void GameSession::TickRotors() {
    rotorTimer-=FixedStep();
    if(rotorTimer<=.000001f) {
        rotorTimer+=2;
        for(auto& rotor:rotors){rotor.rotating=true;rotor.progress=0;sounds.push_back(L"rotorAudio");}
    }
    bool changed=false;
    for(size_t i=0;i<rotors.size();++i) {
        auto& rotor=rotors[i];if(!rotor.rotating)continue;
        const float before=rotor.Angle();
        rotor.progress=std::min(1.0f,rotor.progress+FixedStep()/OriginalActors::RotorRotationTime);
        const float angle=rotor.Angle();
        if(checkpoint.valid&&checkpoint.rotor==int(i)) {
            rotor.Transform(checkpoint.x,checkpoint.y,checkpoint.x,checkpoint.y,angle-before);checkpoint.rotation-=angle-before;
        }
        if(attachedRotor==int(i)&&!moving) {
            const float oldX=x,oldY=y;rotor.Transform(x,y,x,y,angle-before);
            playerAnimation.rotation-=angle-before;
            CheckActorContact(oldX,oldY,x,y);CheckTeethContact(oldX,oldY,x,y);CheckLightContact(oldX,oldY,x,y);
            CheckMonkeyContact(oldX,oldY,x,y);CheckSpikeContact(oldX,oldY,x,y);CheckSnakeContact(oldX,oldY,x,y);
        }
        for(auto& actor:actors)if(actor.rotor==int(i)) {
            rotor.Transform(actor.rotorX,actor.rotorY,actor.x,actor.y,angle);actor.rotation=angle;
        }
        for(auto& effect:playerEffects)if(effect.rotor==int(i)) {
            rotor.Transform(effect.x,effect.y,effect.x,effect.y,angle-before);
            effect.rotation-=angle-before;
        }
        // Original rotor explicitly checks spike proximity throughout the arc.
        for(const auto& tile:rotor.tiles)if(tile.type==8) {
            float px=0,py=0;rotor.Transform(float(tile.index%width),float(tile.index/width),px,py,angle);
            if((x-px)*(x-px)+(y-py)*(y-py)<1&&state==State::Playing)DamageByObstacle(px,py);
        }
        if(rotor.progress>=1) {
            for(auto& tile:rotor.tiles) {
                const int dx=tile.index%width-rotor.x,dy=tile.index/width-rotor.y;
                const int nx=rotor.x-rotor.direction*dy,ny=rotor.y+rotor.direction*dx;
                tile.type=TurnTile(tile.type,rotor.direction);
                if(nx>=0&&ny>=0&&nx<width&&ny<height)tile.index=ny*width+nx;
            }
            for(auto& actor:actors)if(actor.rotor==int(i)) {
                actor.x=std::round(actor.x);actor.y=std::round(actor.y);actor.rotorX=actor.x;actor.rotorY=actor.y;actor.rotation=0;
                const int dx=actor.dx;actor.dx=-rotor.direction*actor.dy;actor.dy=rotor.direction*dx;
            }
            rotor.turns+=rotor.direction;rotor.rotating=false;rotor.progress=0;changed=true;
            if(attachedRotor==int(i)){x=std::round(x);y=std::round(y);enteredCell=-1;}
        }
    }
    if(changed) {
        // Unity keeps stationary pickups underneath moving rotor objects.
        // Restore their layer before overlaying every rotor's new footprint.
        for(size_t index=0;index<cells.size();++index)if(rotorCells[index]>=0)cells[index]=rotorBackground[index];
        rotorBackground=cells;
        rotorCells.assign(cells.size(),-1);
        for(size_t i=0;i<rotors.size();++i) {
            const auto& rotor=rotors[i];rotorCells[rotor.y*width+rotor.x]=int(i);
            for(const auto& tile:rotor.tiles){rotorCells[tile.index]=int(i);cells[tile.index]=tile.type;}
        }
        RebuildPortalLinks();
    }
}
}
