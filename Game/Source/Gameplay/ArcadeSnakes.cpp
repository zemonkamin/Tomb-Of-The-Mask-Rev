#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalArcade.h"
#include "Gameplay/OriginalActors.h"
#include "Gameplay/TileRules.h"
#include <cmath>
#include <algorithm>
namespace Tomb {
void GameSession::TickArcadeSnakes(bool enabled) {
    if(arcadeSchedule.TickSnakeTimer(FixedStep(),enabled)) {
        arcadeSnakeStart=float(arcadeNextBottom);
        arcadeSnakesRemaining=1+Random(OriginalArcade::SnakeCountMax[std::min(6,ArcadeZone())]);
    }
    if(!enabled||!arcadeSchedule.snakeGenerating||y>arcadeSnakeStart)return;
    GenerateArcadeSnake();
}
void GameSession::GenerateArcadeSnake() {
    const int cycles=1+int(Random(OriginalArcade::SnakeCyclesMax[std::min(6,ArcadeZone())]));
    const int spacing=1+int(Random(3)),row=int(std::round(arcadeSnakeStart))-6-int(Random(3));
    int direction=Random(2)?1:-1;std::vector<SnakeLine> lines;
    for(int cycle=0;cycle<cycles;++cycle,direction=-direction) {
        SnakeLine line;line.originY=row-cycle*spacing;line.dx=direction;
        if(line.originY<0||line.originY>=height)continue;
        // UpdateSnake casts through the Wall layer across this 13-tile lane.
        // Build the same solid/gap sequence from the retained grid and rotors.
        int first=-1,last=-1;
        for(int n=0;n<13;++n) {
            const int col=arcadeLaneLeft+(direction>0?n:12-n);
            const auto tile=Tile(col,line.originY);
            if(IsWall(tile)||tile==73||tile==74||tile==85||tile==97||tile==109||tile==110) {
                if(first<0)first=col;last=col;
            }
        }
        if(first<0||first==last)continue;
        line.originX=first;
        for(int col=first+direction;col!=last;col+=direction) {
            const auto tile=Tile(col,line.originY);
            line.gaps.push_back(IsWall(tile)||tile==73||tile==74||tile==85||tile==97||tile==109||tile==110?0:1);
        }
        while(!line.gaps.empty()&&!line.gaps.back())line.gaps.pop_back();
        const auto firstGap=std::find(line.gaps.begin(),line.gaps.end(),1);
        if(firstGap!=line.gaps.end()) {
            // RaycastAll chooses the last solid brick before the first gap,
            // not the outermost wall of a contiguous run of bricks.
            line.originX+=int(firstGap-line.gaps.begin())*direction;
            line.gaps.erase(line.gaps.begin(),firstGap);lines.push_back(line);
        }
    }
    if(!lines.empty()) {
        Snake snake;snake.originX=lines[0].originX;snake.originY=lines[0].originY;
        snake.dx=lines[0].dx;snake.dy=lines[0].dy;snake.gaps=lines[0].gaps;
        snake.active=true;snake.effectId=nextArcadeSnakeEffect++;
        snake.following.assign(lines.begin()+1,lines.end());snakes.push_back(snake);
        const float dx=x-snake.originX,dy=y-snake.originY,distance=std::sqrt(dx*dx+dy*dy)*.12f;
        sounds.push_back(SoundCue(L"snakePrestartAudio",std::max(0.0f,1-distance/2.25f)));
    }
    arcadeSnakeStart-=cycles*spacing+10;
    if(arcadeSnakesRemaining>0)--arcadeSnakesRemaining;
    if(!arcadeSnakesRemaining)arcadeSchedule.ResetSnakeTimer();
}
}
