#include "Gameplay/GameSession.h"
#include "Gameplay/TileRules.h"
#include "Gameplay/OriginalActors.h"
#include "Core/Collision.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
void GameSession::InitializeSnakes() {
    snakes.clear();
    int endpoints[6][3];for(auto& group:endpoints)for(auto& p:group)p=-1;
    for(int row=height-1;row>=0;--row)for(int col=0;col<width;++col) {
        const int t=Tile(col,row);
        if(t<80||t>142)continue;
        const int group=(t-80)/12,kind=(t-80)%12;
        if(group<6&&kind<3)endpoints[group][kind]=row*width+col;
    }
    for(auto& group:endpoints) {
        if(group[0]>=0)cells[group[0]]=3; // SnakeEnter: destination wall.
        if(group[1]>=0)cells[group[1]]=5; // SnakeExit: emitting wall.
        if(group[2]>=0)cells[group[2]]=19; // Trigger carries an ordinary coin.
    }
    for(auto& group:endpoints) {
        if(group[0]<0||group[1]<0||group[2]<0)continue;
        Snake snake;snake.originX=group[1]%width;snake.originY=group[1]/width;
        const int tx=group[0]%width,ty=group[0]/width;
        if((tx!=snake.originX&&ty!=snake.originY)||(tx==snake.originX&&ty==snake.originY))continue;
        snake.dx=tx==snake.originX?0:tx>snake.originX?1:-1;
        snake.dy=ty==snake.originY?0:ty>snake.originY?1:-1;
        const int length=std::abs(tx-snake.originX)+std::abs(ty-snake.originY);
        snake.trigger=group[2];snake.effectId=unsigned(snakes.size()+1);
        for(int i=1;i<length;++i)snake.gaps.push_back(IsWall(Tile(snake.originX+snake.dx*i,snake.originY+snake.dy*i))?0:1);
        if(!snake.gaps.empty())snakes.push_back(snake);
    }
}
void GameSession::ActivateSnakeTrigger(int index) {
    for(auto& snake:snakes)if(snake.alive&&!snake.active&&snake.trigger==index) {
        snake.active=true;
        const float dx=(x-snake.originX-snake.dx*.5f)*.12f,dy=(y-snake.originY-snake.dy*.5f)*.12f;
        sounds.push_back(SoundCue(L"snakePrestartAudio",std::max(0.0f,1-std::sqrt(dx*dx+dy*dy)/2.25f)));
    }
}
void GameSession::CheckSnakeContact(float ax,float ay,float bx,float by) {
    if(state!=State::Playing)return;
    const float radius=OriginalActors::PlayerRadius/.12f;
    for(auto& snake:snakes)for(size_t i=0;i<snake.gaps.size();++i)if(snake.Dangerous(i)) {
        const float px=float(snake.originX+snake.dx*int(i+1)),py=float(snake.originY+snake.dy*int(i+1));
        // SnakePart's full 0.12-square collider is enabled only after its centre
        // is covered by the moving body, independently of the partial sprite.
        if(Collision::SegmentBoxDistance2(ax,ay,bx,by,px,py,.5f)<radius*radius){if(PowerupActive(2)||ConsumeShield())snake.alive=false;else Die();return;}
    }
}
void GameSession::TickSnakes() {
    for(auto& snake:snakes) {
        if(!snake.alive||!snake.active)continue;
        const float rootY=snake.originY+snake.dy*.5f;
        if((rootY-y)*.12f>2){snake.alive=false;continue;}
        snake.volume=std::min(1.0f,snake.volume+FixedStep());
        if(snake.delay>0){snake.delay=std::max(0.0f,snake.delay-FixedStep());continue;}
        if(snake.particleEdges.size()!=snake.gaps.size()*2)snake.particleEdges.assign(snake.gaps.size()*2,0);
        snake.particleTimeout+=FixedStep();const bool emit=snake.particleTimeout+.000001f>=.05f;
        if(emit)snake.particleTimeout=std::max(0.0f,snake.particleTimeout-.05f);
        for(size_t i=0;i<snake.gaps.size();++i)for(int edge=0;edge<2;++edge) {
            const bool boundary=snake.gaps[i]&&(edge==0?(i==0||!snake.gaps[i-1]):(i+1==snake.gaps.size()||!snake.gaps[i+1]));
            const bool active=boundary&&snake.path>i+(edge?1:0)&&snake.path-23<i+(edge?1:0);
            const size_t id=i*2+edge;
            if(active&&!PowerupActive(2)) {
                const float distance=float(i)+(edge?1.5f:.5f);
                const float px=snake.originX+snake.dx*distance,py=snake.originY+snake.dy*distance;
                const float rotation=snake.dy?-90.0f:0,scale=float(snake.dx?snake.dx:-snake.dy)*(edge?-1:1);
                if(!snake.particleEdges[id])for(int n=0;n<10;++n)worldParticles.Emit(2,px,py,rotation,scale,false,n*.05f);
                else if(emit)worldParticles.Emit(2,px,py,rotation,scale);
            }
            snake.particleEdges[id]=active?1:0;
        }
        const float oldPath=snake.path;
        snake.path+=OriginalActors::SnakeSpeed/.12f*FixedStep();
        const float dx=(x-snake.originX-snake.dx*.5f)*.12f,dy=(y-snake.originY-snake.dy*.5f)*.12f;
        const float volume=std::max(0.0f,1-std::sqrt(dx*dx+dy*dy)/1.5f);
        snake.animation+=FixedStep();
        if(snake.animation>=.1f){snake.animation-=.1f;snake.frame=(snake.frame+1)%3;}
        for(size_t i=0;i<snake.gaps.size();++i)if(snake.gaps[i]) {
            const bool left=i==0||!snake.gaps[i-1],right=i+1==snake.gaps.size()||!snake.gaps[i+1];
            if((left&&oldPath<=i&&snake.path>i)||(right&&oldPath<=i+1&&snake.path>i+1))sounds.push_back(SoundCue(L"snakeExitAudio",volume));
        }
        if(snake.path>snake.gaps.size()+23) {
            if(snake.nextLine<snake.following.size()) {
                const auto& line=snake.following[snake.nextLine++];
                snake.originX=line.originX;snake.originY=line.originY;snake.dx=line.dx;snake.dy=line.dy;snake.gaps=line.gaps;
                snake.path=0;snake.delay=1;snake.animation=0;snake.frame=0;
                snake.particleEdges.clear();snake.particleTimeout=0;
                sounds.push_back(L"snakePrestartAudio");
            } else snake.alive=false;
        }
    }
    CheckSnakeContact(x,y,x,y);
}
}
