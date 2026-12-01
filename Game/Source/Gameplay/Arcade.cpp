#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalArcade.h"
#include "Gameplay/OriginalMasks.h"
#include "Gameplay/TileRules.h"
#include <algorithm>
#include <fstream>
#include <iterator>
namespace Tomb {
void GameSession::OpenArcade() {
    FinishAttempt();ChangeScreen(State::ArcadeMenu);settingsPopup=languagesPopup=shopPopup=energyPopup=stageInfoPopup=missionsPopup=coinsShopPopup=false;
    energyStoreOverlay=false;energyRefillAge=-1;
}
bool GameSession::StartTutorial(const std::wstring& root) {
    if(!tutorialsEnabled)return false;
    FinishAttempt();settingsPopup=languagesPopup=shopPopup=energyPopup=stageInfoPopup=false;
    if(!Load(root,1,true))return false;
    tutorialMode=true;tutorialSwipes=0;tutorialPart=4;tutorialTime=0;return true;
}
bool GameSession::ReadArcadeSection(int kind,int index,std::vector<unsigned char>& tiles,int& rows) {
    std::ifstream in(arcadeRoot+L"\\Sections\\"+std::to_wstring(kind)+L"_"+std::to_wstring(index)+L".bin",std::ios::binary);
    unsigned short dimensions[2]={};in.read(reinterpret_cast<char*>(dimensions),4);
    if(!in||dimensions[0]!=13||dimensions[1]<1||dimensions[1]>19)return false;
    rows=dimensions[1];tiles.resize(13*rows);in.read(reinterpret_cast<char*>(tiles.data()),tiles.size());return bool(in);
}
bool GameSession::StartArcade(const std::wstring& root) {
    FinishAttempt();arcadeRoot=root;arcadeSections=arcadeZone=0;
    ArcadeSchedule schedule;schedule.Reset(Random(0xffffffffU));
    std::vector<unsigned char> data;
    // GenerateFirstSections: three type-0/index-0 empty sections; four more
    // generated sections. Native LevelLoader offset is (-6,-24), spawn is (0,0).
    for(int i=0;i<7;++i) {
        std::vector<unsigned char> section;int rows=0;
        const auto plan=i<3?ArcadePlan():schedule.Next();
        if(!ReadArcadeSection(plan.type,plan.index,section,rows))return false;
        if(plan.mirrored)MirrorArcadeTiles(section,13,rows);
        if(plan.removeEnemies)RemoveArcadeEnemies(section,13,rows);
        data.insert(data.begin(),section.begin(),section.end());
    }
    const int rows=int(data.size()/13),spawn=(rows-25)*13+6;
    if(spawn<0||spawn>=int(data.size()))return false;
    data[spawn]=1;
    settingsPopup=languagesPopup=shopPopup=energyPopup=stageInfoPopup=false;
    if(!LoadMap(13,rows,data,1,19,true))return false;
    arcadeMode=true;reviveEnabled=true;arcadeSections=4;arcadeResultSaved=false;arcadePowerupCooldown=5;
    missions.ResetOneRun();missions.Increment(1,1);missionAttempt=true;
    arcadeSchedule=schedule;lastArcadePlan=ArcadePlan();arcadeZoneChanging=false;pendingArcadePowerup=0;arcadeLavaSpeed=.19f;
    arcadeLaneLeft=0;arcadeNextBottom=-1;bonusKind=0;bonusRunSpeed=0;arcadeCameraAlign=false;arcadeCameraSpeed=1;arcadeCameraLerp=arcadeCameraOffset=0;
    arcadeSnakeStart=0;arcadeSnakesRemaining=0;
    arcadeTrimmedRows=0;nextArcadeSnakeEffect=unsigned(snakes.size()+1);
    arcadePowerupInWorld=false;
    arcadePowerupScale=1;arcadePowerupWeights.assign(4,10);
    const auto& mask=OriginalMasks::Catalog[std::max(0,std::min(15,activeMask))];
    for(unsigned n=0;n<mask.featureCount;++n) {
        const auto& f=mask.features[n];
        if(f.type==6)arcadeSchedule.bonusScale*=1-f.value*.01f;
        if(f.type>=2&&f.type<=5) {
            arcadePowerupScale*=1-f.value*.01f;
            arcadePowerupWeights[f.type-2]=int(arcadePowerupWeights[f.type-2]*(1+f.value*.01f));
        }
    }
    arcadeSchedule.bonusCooldown*=arcadeSchedule.bonusScale;
    arcadePowerupCooldown=(5+Random(1000000)*.000005f)*arcadePowerupScale;
    lavaY=y+10.5f;return true;
}
bool GameSession::AppendArcadeSection() {
    const auto plan=arcadeSchedule.Next();lastArcadePlan=plan;
    std::vector<unsigned char> tiles;int rows=0;
    if(!ReadArcadeSection(plan.type,plan.index,tiles,rows))return false;
    if(plan.mirrored)MirrorArcadeTiles(tiles,13,rows);
    if(plan.removeEnemies)RemoveArcadeEnemies(tiles,13,rows);
    ProcessSectionPickups(tiles,13,rows,plan.type!=14||plan.index==1,plan.type==11||plan.type==14);
    if(plan.type==14&&plan.index!=1)for(auto& tile:tiles)if(tile==3)tile=BonusWallTile;
    int spawn=0;while(spawn<int(tiles.size())&&tiles[spawn]!=0)++spawn;
    if(spawn==int(tiles.size())){spawn=0;while(spawn<int(tiles.size())&&tiles[spawn]!=19&&tiles[spawn]!=31)++spawn;}
    if(spawn==int(tiles.size()))return false;
    const auto original=tiles[spawn];tiles[spawn]=1;
    GameSession piece;piece.activeMask=activeMask;piece.allScore=allScore;
    if(!piece.LoadMap(13,rows,tiles,arcadeSections+1,0,false))return false;
    piece.cells[spawn]=original;piece.rotorBackground[spawn]=original;
    if(original==19||original==31)++piece.dotsTotal;
    int col=arcadeLaneLeft,row=arcadeNextBottom-rows+1;
    EnsureArcadeRect(col,row,13,rows);MergeArcadePiece(piece,col,row);
    arcadeNextBottom=row-1;++arcadeSections;
    for(size_t n=0;n<piece.cells.size();++n)if(piece.cells[n]==6){AddArcadeHall(col+int(n%13),row+int(n/13));break;}
    return true;
}
void GameSession::ChangeArcadeZone() {
    if(!arcadeMode||arcadeZoneChanging)return;
    arcadeSchedule.SetZone(arcadeSchedule.Zone()+1);arcadeZoneChanging=true;
    worldPaletteDelay=.3f;
    wind.Start(-1,11*.12f,cameraX,cameraY);
    arcadeSchedule.snakeGenerating=false;arcadeSnakesRemaining=0;
    playerAnimation.Change(PlayerPose::LongJump);
    for(auto& trail:playerTrails)if(trail.attached)trail.maximum=2;
    maxArcadeZone=std::max(maxArcadeZone,arcadeSchedule.Zone()+1);
    for(auto& monkey:monkeys)if(monkey.phase!=0)monkey.phase=2;else monkey.alive=false;
    for(auto& snake:snakes)snake.alive=false;
    sounds.push_back(L"newZoneStartAudio");
}
void GameSession::ResetArcadePowerupTimer() {
    // PowerupController.OnRemove (0x1bdc20), both collection and retirement.
    pendingArcadePowerup=0;arcadePowerupInWorld=false;
    arcadePowerupCooldown=(5+Random(1000000)*.000005f)*arcadePowerupScale;
}
void GameSession::TickArcade() {
    if(!arcadeMode)return;
    if(y-arcadeNextBottom<20)AppendArcadeSection();
    TrimArcadeTail();TrimArcadeColumns();
    if(!gameplayActive)return;
    arcadeSchedule.Tick(FixedStep(),!arcadeZoneChanging&&bonusKind==0);
    bool monkeysAllowed=true;
    const auto& mask=OriginalMasks::Catalog[std::max(0,std::min(15,activeMask))];
    for(unsigned n=0;n<mask.featureCount;++n)if(mask.features[n].type==8)monkeysAllowed=false;
    bool snakesAllowed=true;for(unsigned n=0;n<mask.featureCount;++n)if(mask.features[n].type==7)snakesAllowed=false;
    TickArcadeSnakes(snakesAllowed&&lavaActive&&!PowerupActive(2)&&!arcadeZoneChanging&&bonusKind==0);
    if(arcadeSchedule.TickMonkeys(FixedStep(),monkeysAllowed&&lavaActive&&!PowerupActive(2)&&!arcadeZoneChanging&&bonusKind==0))
        AddMonkeys(1+Random(OriginalArcade::MonkeyCountMax[std::min(6,ArcadeZone())]),cameraX);
    if(bonusKind||arcadeZoneChanging||PowerupActive(2)||PowerupActive(3)||PowerupActive(4)||pendingArcadePowerup>0||arcadePowerupInWorld)return;
    arcadePowerupCooldown-=FixedStep();
    if(arcadePowerupCooldown<=0) {
        int total=0;for(int weight:arcadePowerupWeights)total+=weight;
        int roll=int(Random(total));pendingArcadePowerup=1;
        for(int kind=0;kind<4;++kind){roll-=arcadePowerupWeights[kind];if(roll<0){pendingArcadePowerup=kind+1;break;}}
        arcadePowerupCooldown=0;
    }
}
}
