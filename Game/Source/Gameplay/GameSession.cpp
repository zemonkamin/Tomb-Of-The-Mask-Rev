#include "Gameplay/GameSession.h"
#include "Gameplay/TileRules.h"
#include "UI/Localization.h"
#include <limits>
#include <fstream>
#include <cmath>
#include <algorithm>

namespace Tomb {
void GameSession::OpenSettings(){if(settingsPopup)return;settingsPopup=true;languagesPopup=false;settingsTutorialRoot.clear();settingsUi.Open();}
void GameSession::CloseSettings(){if(settingsPopup&&!languagesPopup&&settingsUi.Ready())settingsUi.Close();}
void GameSession::RequestTutorial(const std::wstring& root){
    if(!tutorialsEnabled)return;
    if(!settingsPopup){StartTutorial(root);return;}
    if(languagesPopup||!settingsUi.Ready())return;
    settingsTutorialRoot=root;CloseSettings();
}
void GameSession::OpenLanguages(){
    if(!settingsPopup||!settingsUi.Ready()||languagesPopup)return;
    selectedLanguage=LanguageIndex(language);languagesPopup=true;languageUi.Open();
}
void GameSession::CloseLanguages(){if(languagesPopup&&languageUi.Ready())languageUi.Close();}
bool GameSession::ChooseLanguage(unsigned index){
    if(!languagesPopup||!languageUi.Ready()||index>=10)return false;
    selectedLanguage=index;return true;
}
void GameSession::ApplyLanguage(){
    if(!languagesPopup||!languageUi.Ready())return;
    language=LanguageCode(selectedLanguage);languageOverride=true;CloseLanguages();
}
void GameSession::OpenStageMap() {
    if(introductionStage==6)CloseShop();
    FinishAttempt();ChangeScreen(State::StageMap);stageInfoPopup=energyPopup=false;
    energyStoreOverlay=false;energyRefillAge=-1;stageInfoRoot.clear();stageInfoPlay=false;
    settingsPopup=languagesPopup=shopPopup=missionsPopup=coinsShopPopup=false;
    selectedStage=introductionStage==7?2:progress.LastUnlocked();mapFocusRequested=true;
}
bool GameSession::SelectStage(int index) {
    if(state!=State::StageMap||index<1||index>progress.LastUnlocked())return false;
    selectedStage=index;
    if(energy.count<1){OpenEnergy();return false;}
    stageInfoPopup=true;stageInfoUi.Open();stageInfoPlay=false;stageInfoRoot.clear();return true;
}
bool GameSession::BuyShield() {
    const int cost=ShieldCost();
    if((!stageInfoPopup&&!(shopPopup&&shopTab==1))||shields>=10||coins<cost)return false;
    coins-=cost;++shields;if(introductionStage==5)introductionStage=6;sounds.push_back(L"uiBuy");return true;
}
bool GameSession::StartStage(const std::wstring& root,int index) {
    FinishAttempt();
    if(energy.count<1&&IntroductionActive()&&freePurchases)energy.Refill(coins);
    if(energy.count<1){OpenEnergy();return false;}
    if(!Load(root,index,true))return false;
    energy.Spend();attemptReserved=true;reviveEnabled=true;stageInfoPopup=energyPopup=missionsPopup=false;
    missions.ResetOneRun();missionAttempt=true;
    if(index==2&&(introductionStage==7||introductionStage==8)){introductionStage=8;tutorialMode=true;tutorialPart=1;tutorialTime=0;}
    return true;
}
void GameSession::FinishAttempt() {
    SettleMissions();
    if(arcadeMode&&!arcadeResultSaved) {
        lastArcadeScore=score;bestArcadeScore=std::max(bestArcadeScore,score);
        const int credit=std::max(0,score-settledScore);
        if(credit>0&&allScore<=std::numeric_limits<std::int64_t>::max()-credit)allScore+=credit;
        settledScore=std::max(settledScore,score);
        arcadeResultSaved=true;
    }
    if(!attemptReserved)return;
    // GenerateStage reserves energy. SaveGameResults returns an unused attempt;
    // StageCompleted refunds a successful attempt independently of movement.
    if(!energy.unlimited&&(!gameplayActive||state==State::Complete))energy.SetCount(energy.count+1);
    const int credit=std::max(0,score-settledScore);
    if(credit>0&&allScore<=std::numeric_limits<std::int64_t>::max()-credit)allScore+=credit;
    settledScore=std::max(settledScore,score);
    attemptReserved=false;
}
bool GameSession::Load(const std::wstring& root, int index,bool preparePickups) {
    std::ifstream in(root + L"\\Levels\\" + std::to_wstring(index) + L".bin", std::ios::binary);
    unsigned short dimensions[2] = {};
    in.read(reinterpret_cast<char*>(dimensions), 4);
    if (!in || !dimensions[0] || !dimensions[1] || dimensions[0] > 255 || dimensions[1] > 255)
        return false;
    std::vector<unsigned char> data(dimensions[0] * dimensions[1]);
    in.read(reinterpret_cast<char*>(data.data()), data.size());
    if (!in) return false;
    unsigned char lavaSpeed = 0;
    std::ifstream metadata(root + L"\\Levels\\" + std::to_wstring(index) + L".lava", std::ios::binary);
    metadata.read(reinterpret_cast<char*>(&lavaSpeed), 1);
    return LoadMap(dimensions[0], dimensions[1], data, index, lavaSpeed,preparePickups);
}

bool GameSession::LoadMap(int columns, int rows, const std::vector<unsigned char>& tiles, int index,
                          unsigned char stageLavaSpeed,bool preparePickups) {
    if (columns <= 0 || rows <= 0 || columns > 255 || rows > 255 ||
        tiles.size() != static_cast<size_t>(columns * rows)) return false;
    auto spawn = std::find(tiles.begin(), tiles.end(), 1);
    if (spawn == tiles.end()) return false;
    const int spawnIndex = static_cast<int>(spawn - tiles.begin());
    ++runGeneration;
    width = columns;
    arcadeMode=tutorialMode=false;
    missionAttempt=missionStageSaved=missionsPopup=false;settledMissionDots=settledMissionStars=settledMissionScore=0;
    tutorialPart=0;tutorialTime=0;
    arcadeLaneLeft=0;arcadeNextBottom=-1;bonusKind=0;bonusRunSpeed=0;
    arcadeSnakeStart=0;arcadeSnakesRemaining=0;
    arcadeLaneChanged=false;
    height = rows;
    cells = tiles;
    stage = index;
    worldColors.Reset((std::max(1,index)-1)/5);worldPaletteDelay=0;
    stars = score = dotsCollected = dotsTotal = 0;
    resultShowDots=true;resultPrizeEarned=false;resultChestOpened=false;screenElapsed=0;presentedState=State::Playing;
    animationTime = elapsed = accumulator = swipeTimeout = skipMovementTime = 0;
    playerAnimation.Reset();playerEffects.clear();playerTrails.clear();worldParticles.Reset();powerupGlows.clear();gameplayAudio.Reset();
    wind.Reset(0x85ebca6bU*unsigned(index)+1);
    rouletteMode=0;rewardEffects.Reset();rouletteUi.Reset();
    bonusEoloY=bonusEoloAge=0;
    reviveEnabled=revivePopup=reviving=reviveOffered=false;revivesUsed=settledScore=0;reviveRemaining=5;checkpoint=Checkpoint();
    moving = false;
    directionX = directionY = queuedX = queuedY = 0;
    supportTimerCell = -1;
    enteredCell = spawnIndex;
    targetX = spawnIndex % width;
    targetY = spawnIndex / width;
    x = static_cast<float>(targetX);
    y = static_cast<float>(targetY);
    cameraX=x;cameraY=y;
    sounds.clear();
    lavaSpeedByte = stageLavaSpeed;
    lavaY = static_cast<float>(height - 1) + 10.5f;
    lavaActive = false;
    lavaInverted=false;shieldRemaining=shieldAge=shieldCooldown=doubleTapRemaining=0;
    powerupTime.assign(5,0);powerupDuration.assign(5,0);powerupSlot0=powerupSlot1=-1;
    dotsToCoinsCount=0;magnetPickups.clear();scoreMultiplier=PlayerLevel();
    movementInterrupted=false;
    portalLinks.assign(cells.size(), -1);
    timerWalls.assign(cells.size(), 0);
    bounces.assign(cells.size(), 0);
    int endpoints[7][2];
    for (auto& group : endpoints) group[0] = group[1] = -1;
    randomState=0x9e3779b9u*unsigned(stage)+1;
    if(randomState==0)randomState=1;
    if(preparePickups)PreparePickups();
    InitializeMonkeys();
    InitializeSnakes();
    InitializePlatforms();
    // Match AddPortals' scan of the shipping bottom-up map data.
    for (int row = height - 1; row >= 0; --row) {
        for (int column = 0; column < width; ++column) {
            const int cell = row * width + column;
            const auto tile = cells[cell];
            if (tile == 19 || tile == 31) ++dotsTotal;
            const int group = PortalGroup(tile);
            if (group >= 0) endpoints[group][endpoints[group][0] < 0 ? 0 : 1] = cell;
        }
    }
    for (auto& group : endpoints) {
        if (group[0] >= 0 && group[1] >= 0) {
            portalLinks[group[0]] = group[1];
            portalLinks[group[1]] = group[0];
        }
    }
    ChangeScreen(State::Playing);
    confirmExitPopup=false;pauseUi.Settle();confirmExitUi.Settle();pauseRoot.clear();
    energyStoreOverlay=false;energyRefillAge=-1;stageInfoPlay=false;stageInfoRoot.clear();energyUi.Settle();stageInfoUi.Settle();
    resultUi.Settle();resultRoot.clear();
    InitializeActors();
    InitializeTeeth();
    InitializeSpikes();
    InitializeLightBalls();
    InitializeRotors();
    CaptureCheckpoint();
    return true;
}

unsigned char GameSession::Tile(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= width || ty >= height) return 3;
    return cells[ty * width + tx];
}

bool GameSession::IsSolid(int tx, int ty) const {
    return StaticSolid(tx,ty)||PlatformOccupies(float(tx),float(ty));
}
bool GameSession::StaticSolid(int tx, int ty) const {
    auto tile = Tile(tx, ty);
    const int rotor=CellRotor(ty*width+tx);
    if(tx>=0&&ty>=0&&tx<width&&ty<height&&rotor>=0&&rotors[rotor].rotating)tile=0;
    return RotatingSolid(float(tx),float(ty))||IsWall(tile) || tile == 109 || tile==110 || tile == 73 || tile == 74 || tile == 85 || tile == 97 || tile==102 ||
        (tile == 121 && TimerRemaining(ty * width + tx) > 0);
}
int GameSession::PairedPortal(int index) const {
    return index >= 0 && index < static_cast<int>(portalLinks.size()) ? portalLinks[index] : -1;
}
float GameSession::TimerRemaining(int index) const {
    return index >= 0 && index < static_cast<int>(timerWalls.size()) ? timerWalls[index] : 0;
}
float GameSession::BounceCooldown(int index) const {
    return index >= 0 && index < static_cast<int>(bounces.size()) ? bounces[index] : 0;
}

void GameSession::Swipe(int dx, int dy) {
    if (state != State::Playing || reviving || missionsPopup || energyPopup || settingsPopup || languagesPopup || shopPopup || std::abs(dx) + std::abs(dy) != 1) return;
    if(!AcceptTutorialSwipe(dx,dy))return;
    if(bonusKind==1&&dy)return;
    if (moving) {
        queuedX = dx;
        queuedY = dy;
        swipeTimeout = 0.1f;
        return;
    }
    if(attachedRotor>=0&&rotors[attachedRotor].rotating){queuedX=dx;queuedY=dy;swipeTimeout=.1f;return;}
    const int tx = static_cast<int>(std::round(x));
    const int ty = static_cast<int>(std::round(y));
    // CanJumpWithDirection rejects a blocked launch without a jump sound.
    if ((StaticSolid(tx + dx, ty + dy) && Tile(tx + dx, ty + dy) != 12)||PlatformBlocksJump(dx,dy)) return;
    directionX = dx;
    directionY = dy;
    supportTimerCell = -1;
    targetX = x;
    targetY = y;
    if(dx&&std::abs(x-std::round(x))>.0001f)targetX=dx>0?std::ceil(x):std::floor(x);
    if(dy&&std::abs(y-std::round(y))>.0001f)targetY=dy>0?std::ceil(y):std::floor(y);
    attachedPlatform=-1;
    attachedRotor=-1;
    moving = true;
    if(tutorialMode)++tutorialSwipes;
    if(!gameplayActive){gameplayActive=true;cannonTimer+=1.0f;fishTimer+=2.0f;}
    animationTime = 0;
    playerAnimation.Launch(dx,dy);AddPlayerEffect(PlayerEffectKind::Jump,x,y,true);
    StartPlayerTrail();
    lavaActive = lavaSpeedByte > 0&&bonusKind==0&&tutorialPart==0;
    const auto jump=activeMask==0?std::wstring(L"jumpAudio"):L"maskJump"+std::to_wstring(activeMask);
    sounds.push_back(SoundCue(jump.c_str()));
}
void GameSession::Stop() {
    DetachPlayerTrail();
    if(moving&&state==State::Playing) {
        playerAnimation.Land();AddPlayerEffect(PlayerEffectKind::Landing,x,y);
        arcadeCameraLerp=0;if(bonusKind==1)bonusRunSpeed=2;
    }
    moving = false;
    animationTime = 0;
    directionX = directionY = 0;
    if(arcadeMode&&arcadeZoneChanging&&state==State::Playing) {
        wind.Stop();
        arcadeZoneChanging=false;sounds.push_back(L"newZoneEndAudio");
        const int row=int(std::round(y))+7;
        if(!bonusKind&&row>=0&&row<height)for(int col=arcadeLaneLeft+1;col<arcadeLaneLeft+12;++col)cells[row*width+col]=3;
    }
}
void GameSession::StopAtWall(int tx, int ty) {
    const auto tile = Tile(tx, ty);
    if(tile!=8)CorrectPlayerTrail(float(tx-directionX),float(ty-directionY));
    x=float(tx-directionX);
    // StopByObjectTransform preserves the continuous vertical coordinate when
    // running. Horizontal landing must not step the automatic climb backwards.
    if(bonusKind!=1)y=float(ty-directionY);
    attachedPlatform=-1;
    attachedRotor=CellRotor(ty*width+tx);
    if(tile==8){DamageByObstacle(float(tx),float(ty));return;}
    Stop();
    sounds.push_back(L"landAudio");
    if (tile == 121) supportTimerCell = ty * width + tx;
    SaveLightCheckpoint();
}
void GameSession::LeaveCell(int index) {
    if(index>=0&&index<int(cells.size())&&cells[index]==12) {
        // PlayerController.OnTriggerExit2D -> CloseBrick.OnRemove: seal behind
        // the player after crossing the trigger, without a score reward.
        cells[index]=rotorBackground[index]=3;
        sounds.push_back(L"iceAudio");
    }
    if (index >= 0 && index < static_cast<int>(timerWalls.size()) && cells[index] == 121 &&
        timerWalls[index] <= 0) {
        // PlayerController.OnTriggerExit2D activates an inactive timer wall.
        timerWalls[index] = 2.0f;
        sounds.push_back(L"timerOpenAudio");
    }
}

bool GameSession::EnterCell(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= width || ty >= height) return false;
    const int index = ty * width + tx;
    if (index == enteredCell) return true;
    LeaveCell(enteredCell);
    enteredCell = index;
    ActivateLightTrigger(index);
    ActivateMonkeyTrigger(index);
    ActivateSnakeTrigger(index);
    auto& tile = cells[index];
    if(tile==6&&arcadeMode&&!bonusKind) {
        tile=0;CreateBonusZone(tx,ty);movementInterrupted=true;skipMovementTime=FixedStep();return false;
    } else if (tile == 19 || tile == 31) {
        AddPlayerEffect(tile==19?PlayerEffectKind::CoinPick:PlayerEffectKind::DotPick,float(tx),float(ty));
        CollectPoint(tile);
        tile = 0;
    } else if(tile>=145&&tile<=148) {
        AddPlayerEffect(PlayerEffectKind::PowerupPick,float(tx),float(ty));
        const int kind=tile-144;tile=0;RemovePowerupGlow(float(tx),float(ty));ActivatePowerup(kind,float(ty));
        if(arcadeMode)ResetArcadePowerupTimer();
    } else if(tile==43&&arcadeMode) {
        if(bonusKind){ExitBonusZone(tx,ty);return false;}
        tile=0;ChangeArcadeZone();
    } else if (tile == 4) {
        AddPlayerEffect(PlayerEffectKind::IceDestroy,float(tx),float(ty));
        ++stars;
        tile = 0;
        sounds.push_back(L"starAudio");
    } else if (tile == 2) {
        if(tutorialMode&&!IntroductionActive()){OpenStageMap();Stop();return false;}
        if(introductionStage==1)dotsCollected=dotsTotal;
        resultShowDots=!progress.PrizeClaimed(stage);
        resultPrizeEarned=false;
        if(stage>=1&&stage<=progress.LastUnlocked()) {
            progress.Complete(stage,stars);
            if(dotsCollected==dotsTotal&&progress.ClaimPrize(stage)) {
                resultPrizeEarned=true;
                if(stage%3==0)++shields;
                else coins+=allDotsReward;
            }
        }
        ChangeScreen(State::Complete);
        AddPlayerEffect(PlayerEffectKind::Exit,float(tx),float(ty));playerAnimation.visible=false;
        Stop();
        sounds.push_back(L"exitAudio");
        return false;
    } else if (moving && PortalGroup(tile) >= 0 && PairedPortal(index) >= 0) {
        const int paired = PairedPortal(index);
        // TeleportWithPortal: paired position + moveDirection * tileSize.
        const int exitX = paired % width + directionX;
        const int exitY = paired / width + directionY;
        if (exitX >= 0 && exitY >= 0 && exitX < width && exitY < height && !IsSolid(exitX, exitY)) {
            DetachPlayerTrail();
            AddPlayerEffect(PlayerEffectKind::Portal,float(tx),float(ty));
            x = static_cast<float>(exitX);
            y = static_cast<float>(exitY);
            targetX = exitX;
            targetY = exitY;
            enteredCell = -1;
            skipMovementTime = FixedStep();
            sounds.push_back(L"portalAudio");
            return false;
        }
    } else if (moving && BounceCooldown(index) <= 0 && BounceDirection(tile, directionX, directionY)) {
        DetachPlayerTrail();
        playerAnimation.Launch(directionX,directionY);
        StartPlayerTrail();
        bounces[index] = 0.1f;
        // Original uses the portal clip (PlayerController offset 0x5c).
        sounds.push_back(SoundCue(L"portalAudio",1,gameplayAudio.Next(3)));
    }
    return true;
}
void GameSession::TickMechanisms() {
    for (size_t i = 0; i < bounces.size(); ++i) {
        bounces[i] = std::max(0.0f, bounces[i] - FixedStep());
        if (timerWalls[i] > 0) {
            timerWalls[i] -= FixedStep();
            if (timerWalls[i] <= 0) {
                if (static_cast<int>(i) == supportTimerCell) timerWalls[i] = 0.01f;
                else { timerWalls[i] = 0; sounds.push_back(L"timerCloseAudio"); }
            }
        }
    }
}

void GameSession::UpdateLava() {
    if (!lavaActive || lavaSpeedByte == 0) return;
    if(lavaInverted) {
        // Native inverted speed is 3 world units/s; story retreat stops 10.5
        // tiles behind the current player position (top-down Y in this port).
        const float target=y+10.5f;
        if(lavaY<target)lavaY=std::min(target,lavaY+FixedStep()*3.0f/.12f);
        if(lavaY>=target)lavaInverted=false;
        return;
    }
    // GenerateStage converts the packed byte to world units/second with *0.01.
    if(arcadeMode)arcadeLavaSpeed=std::min(.38f,arcadeLavaSpeed+FixedStep()*(.01425f-arcadeLavaSpeed/30));
    // UpdateLava slows the front within three tiles and limits lag to 17 tiles.
    const float distance = lavaY - y;
    const float factor = distance >= 3.0f ? 1.0f : (distance / 3.0f + 1.0f) * 0.5f;
    if(!PowerupActive(2))lavaY -= factor * FixedStep() * ((arcadeMode?arcadeLavaSpeed:lavaSpeedByte*.01f)/.12f);
    lavaY = std::min(lavaY, y + 17.0f);
    if (y >= lavaY) {
        DamageByObstacle(x,lavaY,true);
    }
}
void GameSession::Update(float dt) {
    if (!std::isfinite(dt) || dt <= 0) return;
    if(levelNoticeActive){TickLevelNotice(std::min(dt,1.0f/30.0f));return;}
    if(OpenLevelNotice())return;
    if(rouletteMode){screenElapsed+=std::min(dt,1.0f/30.0f);TickRoulette(std::min(dt,1.0f/30.0f));return;}
    if(reviving){TickRevive(std::min(dt,1.0f/30.0f));return;}
    if(presentedState!=state){presentedState=state;screenElapsed=0;resultUi.Settle();}
    const float previousScreenTime=screenElapsed;
    screenElapsed+=std::min(dt,1.0f/30.0f);
    if(shopPopup) {
        shopMaskTime=std::min(.3f,shopMaskTime+std::min(dt,1.0f/30.0f));
        const float step=std::min(dt,1.0f/30.0f);shopAnimationTime=std::fmod(shopAnimationTime+step,600.0f);
        for(auto& age:maskUnlockAge)if(age>=0){age+=step;if(age+.000001f>=11.0f/30)age=-1;}
    }
    if(shopPopup&&coinsShopPopup) {
        const float before=coinsShopUi.time;coinsShopUi.Tick(std::min(dt,1.0f/30.0f));
        if(!coinsShopUi.closing&&before<.3f&&coinsShopUi.time>=.3f)sounds.push_back(L"uiPopup");
        if(coinsShopUi.closing&&before<.1f&&coinsShopUi.time>=.1f)sounds.push_back(SoundCue(L"uiPopup",1,1.4f));
        if(coinsShopUi.Closed()){coinsShopPopup=false;CloseShop();}
        return;
    }
    if(languagesPopup) {
        const float before=languageUi.time;languageUi.Tick(std::min(dt,1.0f/30.0f));
        if(!languageUi.closing&&before<.3f&&languageUi.time>=.3f)sounds.push_back(L"uiPopup");
        if(languageUi.closing&&before<.1f&&languageUi.time>=.1f)sounds.push_back(SoundCue(L"uiPopup",1,1.4f));
        if(languageUi.Closed())languagesPopup=false;
        return;
    }
    if(settingsPopup) {
        const float before=settingsUi.time;settingsUi.Tick(std::min(dt,1.0f/30.0f));
        if(!settingsUi.closing&&before<.3f&&settingsUi.time>=.3f)sounds.push_back(L"uiPopup");
        if(settingsUi.closing&&before<.1f&&settingsUi.time>=.1f)sounds.push_back(SoundCue(L"uiPopup",1,1.4f));
        if(settingsUi.Closed()) {
            settingsPopup=false;
            if(!settingsTutorialRoot.empty()){const auto root=settingsTutorialRoot;settingsTutorialRoot.clear();StartTutorial(root);}
        }
        return;
    }
    if(missionsPopup) {
        const float before=missionUi.time;missionUi.Tick(std::min(dt,1.0f/30.0f));
        if(!missionUi.closing&&before<.3f&&missionUi.time>=.3f)sounds.push_back(L"uiPopup");
        if(missionUi.closing&&before<.1f&&missionUi.time>=.1f)sounds.push_back(SoundCue(L"uiPopup",1,1.4f));
        if(missionUi.Closed()){missionsPopup=false;if(introductionStage==12)introductionStage=13;}
        return;
    }
    if(state==State::Paused){TickPause(std::min(dt,1.0f/30.0f));return;}
    if(energyPopup||stageInfoPopup){TickMapPopup(std::min(dt,1.0f/30.0f));return;}
    TickRevive(std::min(dt,1.0f/30.0f));
    if(resultUi.closing&&ResultScreenVisible()){TickResultClose(std::min(dt,1.0f/30.0f));return;}
    auto crossed=[&](float t){return previousScreenTime<t&&screenElapsed>=t;};
    if(ResultScreenVisible()&&crossed(.3f))sounds.push_back(L"uiPopup");
    if(ResultScreenVisible()&&state==State::Dead&&gameplayActive&&!arcadeMode&&crossed(.75f))sounds.push_back(L"energyLost");
    if(state==State::Complete) {
        static const wchar_t* const starSounds[]={L"resultStar1",L"resultStar2",L"resultStar3"};
        for(int i=0;i<std::min(3,stars);++i)if(crossed(.55f+i*.3f))sounds.push_back(starSounds[i]);
        const float start=stars>0?.55f+.3f*std::min(3,stars):.45f;
        if(resultPrizeEarned&&crossed(start+1))sounds.push_back(L"resultWon");
    }
    if(state==State::Dead||state==State::Complete)FinishAttempt();
    if(energyPopup||settingsPopup||languagesPopup||shopPopup||missionsPopup)return;
    TickTutorial(std::min(dt,1.0f/30.0f));
    if(state==State::Dead||state==State::Complete){TickPlayerEffects(std::min(dt,1.0f/30.0f));TickWind(std::min(dt,1.0f/30.0f));}
    if(state==State::Menu){
        const float previous=menuElapsed;
        menuElapsed+=std::min(dt,1.0f/30.0f);
        if(previous<.1f&&menuElapsed>=.1f)sounds.push_back(L"logoAudio");
        return;
    }
    if (state != State::Playing) return;
    // Serialized TimeManager: Fixed Timestep 1/60, Maximum Allowed Timestep 1/30.
    accumulator += std::min(dt, 1.0f / 30.0f);
    while (accumulator + 0.0000001f >= FixedStep() && state == State::Playing) {
        accumulator = std::max(0.0f, accumulator - FixedStep());
        elapsed += FixedStep();
        animationTime += FixedStep();
        TickWorldColors(FixedStep());
        gameplayAudio.Tick(FixedStep());playerAnimation.Tick(FixedStep());TickPlayerEffects(FixedStep());
        movementInterrupted=false;TickPowerups();TickMagnet();TickArcade();
        // GameController.FixedUpdate: story camera follows the player with
        // Vector2.Lerp(current, position, deltaTime * 10), without edge clamping.
        if(arcadeMode)TickArcadeCamera();
        else {cameraX+=(x-cameraX)*(FixedStep()*10);cameraY+=(y-cameraY)*(FixedStep()*10);}
        TickWind(FixedStep());
        TickMechanisms();
        TickRotors();
        if(state!=State::Playing)break;
        TickPlatforms();
        if(state!=State::Playing)break;
        TickSpikes();
        if(state!=State::Playing)break;
        TickActors();
        if(state!=State::Playing)break;
        TickTeeth();
        if(state!=State::Playing)break;
        TickLightBalls();
        if(state!=State::Playing)break;
        TickMonkeys();
        if(state!=State::Playing)break;
        TickSnakes();
        if(state!=State::Playing)break;
        UpdateLava();
        if (state != State::Playing) break;
        swipeTimeout = std::max(0.0f, swipeTimeout - FixedStep());
        if (skipMovementTime > 0) {
            skipMovementTime = std::max(0.0f, skipMovementTime - FixedStep());
            continue;
        }
        if (!moving && swipeTimeout > 0) {
            const int qx = queuedX, qy = queuedY;
            swipeTimeout = 0;
            Swipe(qx, qy);
        }
        float left = moving ? speed * FixedStep() : 0;
        for (int crossings = 0; moving && left > 0 && crossings < 64; ++crossings) {
            if (std::abs(x - targetX) < 0.0001f && std::abs(y - targetY) < 0.0001f) {
                const int tx=int(std::round(targetX)),ty=int(std::round(targetY));
                if (!EnterCell(tx, ty)) break;
                const int nx = tx + directionX, ny = ty + directionY;
                if (Tile(nx, ny) == 7) {
                    AddPlayerEffect(PlayerEffectKind::IceDestroy,float(nx),float(ny));
                    cells[ny * width + nx] = 0;
                    score += 1 + scoreMultiplier;
                    sounds.push_back(SoundCue(L"iceAudio",1,gameplayAudio.Next(2)));
                }
                const int rotor=CellRotor(ny*width+nx);
                if (StaticSolid(nx, ny)&&(rotor<0||!rotors[rotor].rotating)) { StopAtWall(nx, ny); break; }
                targetX += directionX;
                targetY += directionY;
            }
            const float distance = std::abs(targetX - x) + std::abs(targetY - y);
            const float step = std::min(left, distance);
            const float oldX=x,oldY=y;
            x += directionX * step;
            y += directionY * step;
            CheckPlatformLanding(oldX,oldY,x,y);
            CheckRotorLanding(oldX,oldY,x,y);
            if(state!=State::Playing||movementInterrupted)break;
            CheckActorContact(oldX,oldY,x,y);
            if(state!=State::Playing||movementInterrupted)break;
            CheckTeethContact(oldX,oldY,x,y);
            if(state!=State::Playing||movementInterrupted)break;
            CheckSpikeContact(oldX,oldY,x,y);
            if(state!=State::Playing||movementInterrupted)break;
            CheckLightContact(oldX,oldY,x,y);
            if(state!=State::Playing||movementInterrupted)break;
            CheckMonkeyContact(oldX,oldY,x,y);
            CheckSnakeContact(oldX,oldY,x,y);
            if(state!=State::Playing||!moving||movementInterrupted)break;
            left -= step;
            if (std::abs(x - targetX) < 0.0001f && std::abs(y - targetY) < 0.0001f) {
                if (!EnterCell(int(std::round(targetX)),int(std::round(targetY)))) break;
            }
            if (step <= 0) break;
        }
        TickBonusRun();
    }
}
void GameSession::Back() {
    if(levelNoticeActive){CloseLevelNotice();return;}
    if(IntroductionActive()) {
        if(state==State::Playing&&introductionStage!=8){Pause();return;}
        if(state==State::Paused){RequestPauseAction(0);return;}
        return;
    }
    if(rouletteMode){if(rouletteMode==2)ClaimChestReward();return;}
    if(reviving)return;
    if(revivePopup){DeclineRevive();return;}
    if(missionsPopup){CloseMissions();return;}
    if(energyStoreOverlay&&shopPopup){CloseShop();return;}
    if(energyPopup){CloseEnergy();return;}
    if(languagesPopup){CloseLanguages();return;}
    if(settingsPopup){CloseSettings();return;}
    if(shopPopup){CloseShop();return;}
    if(stageInfoPopup){CloseStageInfo();return;}
    if(confirmExitPopup){ConfirmExit(false);return;}
    if (state == State::Playing) Pause();
    else if (state == State::Paused) RequestPauseAction(0);
    else if(state==State::Dead||state==State::Complete)RequestResultAction(1);
    else {FinishAttempt();ChangeScreen(State::Menu);menuElapsed=3.1f;}
}
}
