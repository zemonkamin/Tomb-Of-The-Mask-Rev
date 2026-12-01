#pragma once
#include <algorithm>
#include "Gameplay/PlayerAnimation.h"
#include <vector>
#include <string>
#include <cstdint>
#include "Gameplay/Actor.h"
#include "Gameplay/SpikeTrap.h"
#include "Gameplay/LightBall.h"
#include "Gameplay/Monkey.h"
#include "Gameplay/MovingPlatform.h"
#include "Gameplay/Snake.h"
#include "Core/SoundCue.h"
#include "Core/GameplayAudio.h"
#include "Gameplay/Rotor.h"
#include "Gameplay/StoryProgress.h"
#include "Gameplay/Energy.h"
#include "Gameplay/Teeth.h"
#include "Gameplay/ArcadeSchedule.h"
#include "Gameplay/Missions.h"
#include "Gameplay/Wind.h"
#include "Gameplay/RewardEffects.h"
#include "UI/RoulettePresentation.h"
#include "UI/MissionPresentation.h"
#include "UI/SettingsPresentation.h"
#include "UI/LanguagePresentation.h"
#include "UI/CoinsShopPresentation.h"
#include "Gameplay/WorldParticles.h"
#include "Gameplay/WorldColors.h"
namespace Tomb {
enum class State { Menu, StageMap, Playing, Paused, Dead, Complete, ArcadeMenu };
class GameSession {
public:
    std::uint64_t runGeneration=0;
    std::uint64_t effectResetGeneration=0;
    WorldParticles worldParticles;
    WorldColors worldColors;
    bool Load(const std::wstring& root, int stage,bool preparePickups=false);
    bool LoadMap(int columns, int rows, const std::vector<unsigned char>& tiles, int index = 1,
                 unsigned char stageLavaSpeed = 0,bool preparePickups=false);
    void Swipe(int dx,int dy);
    void Update(float dt);
    void Back();
    void ChangeScreen(State next){state=presentedState=next;screenElapsed=0;resultUi.Settle();}
    void Pause();
    void RequestPauseAction(int action,const std::wstring& root=L"");
    void ConfirmExit(bool leave);
    bool ResultScreenVisible()const;
    bool ResultInputReady()const;
    LanguagePresentation ResultPresentation()const;
    void RequestResultAction(int action,const std::wstring& root=L"");
    LanguagePresentation resultUi;
    int resultAction=0,resultIndex=1;
    std::wstring resultRoot;
    LanguagePresentation pauseUi,confirmExitUi;
    bool confirmExitPopup=false,confirmExitAccepted=false;
    int pauseAction=0;
    std::wstring pauseRoot;
    bool StartStage(const std::wstring& root,int index);
    void OpenArcade();
    bool StartArcade(const std::wstring& root);
    bool StartTutorial(const std::wstring& root);
    bool StartIntroduction(const std::wstring& root);
    bool ResumeIntroduction(const std::wstring& root);
    std::wstring SerializeIntroduction() const;
    bool RestoreIntroduction(const std::wstring& value);
    bool tutorialsEnabled=true;
    bool IntroductionActive() const {return tutorialsEnabled&&introductionStage<13;}
    int introductionStage=13;
    bool IntroductionAllows(int action) const;
    int IntroductionAction() const;
    void ExitStageResults();
    void CloseShop();
    void CloseMissions();
    bool OpenRewardChest();
    bool CanOpenResultChest() const {return state==State::Complete&&!shopPopup&&!resultChestOpened&&(freePurchases||introductionStage==1);}
    bool ClaimChestReward();
    bool CanDoubleChestReward() const;
    bool DoubleChestReward();
    float RouletteArrowAngle() const {return rouletteArrow;}
    int rouletteMode=0,rouletteRewardType=0,rouletteRewardValue=0,rouletteSector=0;
    int roulettePlays=0;
    float rouletteRotation=0,rouletteSpeed=0,rouletteDelay=0,rouletteElapsed=0;
    float roulettePrizeElapsed=0;
    bool rouletteDoubled=false;
    RewardEffects rewardEffects;
    RoulettePresentation rouletteUi;
    bool RouletteInputReady() const {return rouletteMode==2&&rouletteUi.Ready();}
    void FinishAttempt();
    void OpenStageMap();
    bool SelectStage(int index);
    void OpenEnergy();
    void CloseEnergy();
    bool RefillEnergy();
    void CloseStageInfo();
    void PlaySelectedStage(const std::wstring& root);
    LanguagePresentation energyUi,stageInfoUi;
    float energyRefillAge=-1;
    bool energyStoreOverlay=false,stageInfoPlay=false;
    int stageInfoIndex=1;
    std::wstring stageInfoRoot;
    bool BuyShield();
    bool ActivateShield();
    bool ActivatePowerup(int kind,float pickupRow);
    bool PowerupActive(int kind) const;
    float PowerupFraction(int kind) const;
    int PowerupBar(int slot) const;
    int PowerupLevel(int kind) const;
    int PowerupEffect(int kind) const;
    int PowerupCost(int kind) const;
    bool UpgradePowerup(int kind);
    void TapGameplay();
    void OpenSettings();
    void CloseSettings();
    void RequestTutorial(const std::wstring& root);
    SettingsPresentation settingsUi;
    std::wstring settingsTutorialRoot;
    void OpenLanguages();
    void CloseLanguages();
    LanguagePresentation languageUi;
    bool ChooseLanguage(unsigned index);
    void ApplyLanguage();
    void OpenShop(bool modal=false);
    bool SelectShopTab(int tab);
    void OpenMissions();
    bool ClaimMission(int slot);
    Missions missions;
    MissionPresentation missionUi;
    MissionInfo DisplayMission(int slot,bool previous=false)const{return previous&&missionUi.changingSlot==slot?missionUi.previous:missions.Info(slot);}
    bool missionsPopup=false;
    void EnableFreePurchases();
    void OpenStore();
    bool ClaimProduct(int index);
    bool CanClaimProduct(int index) const;
    bool ProductOwned(int index) const;
    bool RestoreFreePurchases();
    bool OpenFreeChest();
    void ApplyDailyPremium(std::int64_t utcSeconds);
    std::wstring SerializePurchases() const;
    bool RestorePurchases(const std::wstring& value);
    bool CanSelectMask(int index) const;
    int ShieldCost() const {return freePurchases?0:200;}
    int PlayerLevel() const;
    float PlayerLevelProgress() const;
    bool OpenLevelNotice();
    bool CloseLevelNotice();
    bool LevelNoticeUnlocksMask() const;
    bool LevelNoticeReady() const {return levelNoticeActive&&!levelNoticeClosing&&levelNoticeTime+.000001f>=1.05f;}
    std::wstring SerializeLevelNotices() const;
    bool RestoreLevelNotices(const std::wstring& value);
    int acknowledgedLevel=1,levelNoticeValue=0;
    bool levelNoticeActive=false,levelNoticeClosing=false;
    float levelNoticeTime=0;
    RewardEffects levelNoticeStars;
    bool MaskPurchased(int index) const;
    bool MaskUnlocked(int index) const;
    bool BuyOrSelectMask(int index);
    std::wstring MaskButtonText(int index) const;
    unsigned char Tile(int x,int y) const;
    bool IsMoving() const { return moving; }
    bool IsSolid(int tx, int ty) const;
    int PairedPortal(int index) const;
    float TimerRemaining(int index) const;
    float BounceCooldown(int index) const;
    int AttachedPlatform() const { return attachedPlatform; }
    int AttachedRotor() const { return attachedRotor; }
    int CellRotor(int index) const;
    int ArcadeZone() const {return arcadeSchedule.Zone();}
    ArcadePlan LastArcadePlan() const {return lastArcadePlan;}
    int ArcadeTrimmedRows() const {return arcadeTrimmedRows;}
    float ArcadePowerupCooldown() const {return arcadePowerupCooldown;}
    int BonusKind() const {return bonusKind;}
    int ArcadeLaneLeft() const {return arcadeLaneLeft;}
    float BonusRunSpeed() const {return bonusRunSpeed;}
    bool GeneratingSnakeSections() const {return arcadeSchedule.snakeGenerating;}
    bool CanRevive() const;
    bool AwaitingRevive() const;
    bool Revive();
    void DeclineRevive();
    int ReviveCost() const {return freePurchases?0:200;}
    int RevivesLeft() const {return std::max(0,(arcadeMode?3:1)-revivesUsed);}
    bool reviveEnabled=false,revivePopup=false,reviving=false;
    int revivesUsed=0;
    float reviveRemaining=5;
    static float FixedStep() { return 1.0f / 60.0f; }
    State state = State::Menu;
    int width=0,height=0,stage=1,coins=0,stars=0,score=0;
    int dotsCollected=0,dotsTotal=0;
    int scoreMultiplier=1,coinMultiplier=1;
    StoryProgress progress;
    int shields=0;
    float shieldRemaining=0,shieldAge=0,shieldCooldown=0;
    std::vector<int> powerupLevels=std::vector<int>(4,1);
    std::vector<float> powerupTime=std::vector<float>(5,0);
    std::vector<float> powerupDuration=std::vector<float>(5,0);
    int powerupSlot0=-1,powerupSlot1=-1,dotsToCoinsCount=0;
    struct MagnetPickup {float x,y;unsigned char tile;};
    std::vector<MagnetPickup> magnetPickups;
    bool lavaInverted=false;
    // RSettings.InitDefaults AllDotsReward=25; online RemoteSettings are not reproduced.
    int allDotsReward=25;
    Energy energy;
    bool attemptReserved=false;
    bool energyPopup=false;
    bool stageInfoPopup=false,mapFocusRequested=true;
    bool settingsPopup=false,languagesPopup=false,languageOverride=false;
    unsigned selectedLanguage=0;
    bool shopPopup=false,shopFocusRequested=true;
    bool shopEmbedded=false;
    bool coinsShopPopup=false;
    CoinsShopPresentation coinsShopUi;
    std::uint64_t shopPresentationGeneration=0;
    int shopTab=0;
    float shopOffset=0;
    float shopAnimationTime=0;
    float shopMaskTime=0;
    std::vector<float> maskUnlockAge=std::vector<float>(16,-1);
    unsigned ShopMaskFrame(int index)const{return !MaskPurchased(index)&&CanSelectMask(index)?(unsigned((shopAnimationTime+.000001f)*10)+5)%6:5;}
    bool shopElasticOffset=false,mapElasticOffset=false;
    int activeMask=0;
    unsigned purchasedMasks=1;
    // Enabled explicitly by the Windows host; raw research sessions keep native prices.
    bool freePurchases=false;
    unsigned purchaseEntitlements=0;
    int freeSpins=0;
    std::int64_t premiumRewardDay=0;
    std::int64_t allScore=0;
    int selectedStage=1;
    float mapOffset=0;
    bool resultShowDots=true,resultPrizeEarned=false,resultChestOpened=false;
    float screenElapsed=0;
    State presentedState=State::Menu;
    float x=0,y=0,elapsed=0;
    float animationTime=0;
    PlayerAnimation playerAnimation;
    Wind wind;
    float bonusEoloY=0,bonusEoloAge=0;
    std::vector<PlayerEffect> playerEffects;
    std::vector<PowerupGlow> powerupGlows;
    std::vector<PlayerTrail> playerTrails;
    float menuElapsed=0;
    float cameraX=0,cameraY=0;
    std::wstring language=L"en";
    bool musicMuted=false,soundMuted=false;
    unsigned char lavaSpeedByte=0;
    float lavaY=0;
    bool lavaActive=false;
    int directionX=0,directionY=0;
    // RSettings.InitDefaults: PlayerSpeed = 5.0; DataManager..cctor: tileSize = 0.12.
    float speed=5.0f/0.12f;
    std::vector<unsigned char> cells;
    std::vector<SoundCue> sounds;
    std::vector<Actor> actors;
    bool gameplayActive=false;
    bool arcadeMode=false,tutorialMode=false;
    int bestArcadeScore=0,lastArcadeScore=0,tutorialSwipes=0;
    int tutorialPart=0;
    float tutorialTime=0;
    int TutorialDirection() const;
    int maxArcadeZone=1;
    std::vector<SpikeTrap> spikeTraps;
    std::vector<LightBall> lightBalls;
    std::vector<Monkey> monkeys;
    std::vector<Rock> rocks;
    std::vector<MovingPlatform> platforms;
    std::vector<Snake> snakes;
    std::vector<Rotor> rotors;
    std::vector<Teeth> teeth;
private:
    void TickLevelNotice(float dt);
    struct Checkpoint {
        float x=0,y=0,rotation=0,scaleX=1;
        int platform=-1,rotor=-1,timer=-1;
        bool valid=false;
    } checkpoint;
    void CaptureCheckpoint();
    void TickRevive(float dt);
    bool reviveOffered=false;
    float reviveRevealTime=-1;
    int settledScore=0;
    bool missionAttempt=false,missionStageSaved=false;
    int settledMissionDots=0,settledMissionStars=0,settledMissionScore=0;
    void SettleMissions();
    bool AcceptTutorialSwipe(int dx,int dy);
    void TickTutorial(float dt);
    void TickRoulette(float dt);
    void ResolveChestReward();
    bool rouletteRewardApplied=false;
    int rouletteOrigin=0,rouletteOriginStage=1,rouletteOriginTab=0;
    float rouletteAccumulator=0,rouletteArrow=0,rouletteHold=1.66f;
    bool rouletteArrowTag=false;
    void AddPlayerEffect(PlayerEffectKind kind,float px,float py,bool attached=false);
    void TickPlayerEffects(float dt);
    void TickPowerupGlows(float dt);
    void RemovePowerupGlow(float px,float py);
    GameplayAudio gameplayAudio;
    float worldPaletteDelay=0;
    void TickWorldColors(float dt);
    void TickWind(float dt);
    void StartPlayerTrail();
    void DetachPlayerTrail();
    void CorrectPlayerTrail(float targetX,float targetY);
    void InitializeTeeth();
    void TickTeeth();
    void CheckTeethContact(float fromX,float fromY,float toX,float toY);
    bool ReadArcadeSection(int kind,int index,std::vector<unsigned char>& tiles,int& rows);
    bool AppendArcadeSection();
    void TickArcade();
    void ChangeArcadeZone();
    void ResetArcadePowerupTimer();
    void ProcessSectionPickups(std::vector<unsigned char>& tiles,int columns,int rows,bool powerups,bool bonus=false);
    void TrimArcadeTail();
    ArcadeSchedule arcadeSchedule;
    ArcadePlan lastArcadePlan;
    bool arcadeZoneChanging=false;
    int arcadeLaneLeft=0,arcadeNextBottom=-1,bonusKind=0;
    float bonusRunSpeed=0,arcadeCameraSpeed=1,arcadeCameraLerp=0,arcadeCameraOffset=0;
    bool arcadeCameraAlign=false;
    bool arcadeLaneChanged=false;
    float arcadeSnakeStart=0;
    unsigned arcadeSnakesRemaining=0;
    void TickArcadeSnakes(bool enabled);
    void GenerateArcadeSnake();
    void RelayoutArcadeGrid(int left,int top,int columns,int rows);
    void EnsureArcadeRect(int& left,int& top,int columns,int rows);
    void MergeArcadePiece(GameSession& piece,int left,int top);
    void AddArcadeHall(int col,int row);
    void CreateBonusZone(int col,int row);
    void ExitBonusZone(int col,int row);
    void TickBonusRun();
    void TickArcadeCamera();
    void TrimArcadeColumns();
    int pendingArcadePowerup=0;
    bool arcadePowerupInWorld=false;
    float arcadeLavaSpeed=.19f;
    int arcadeTrimmedRows=0;
    unsigned nextArcadeSnakeEffect=1;
    float arcadePowerupScale=1;
    std::vector<int> arcadePowerupWeights;
    std::wstring arcadeRoot;
    int arcadeSections=0,arcadeZone=0;
    float arcadePowerupCooldown=5;
    bool arcadeResultSaved=false;
    void TickPowerups();
    void TickMagnet();
    void CollectPoint(unsigned char tile);
    void AddPowerupBar(int kind);
    void PreparePickups();
    void TickShield();
    void EndShield();
    bool ConsumeShield();
    void Die();
    void DamageByObstacle(float hazardX,float hazardY,bool lava=false);
    void HitActor(Actor& actor);
    void HitLightBall(LightBall& ball);
    float doubleTapRemaining=0;
    bool movementInterrupted=false;
    void InitializeRotors();
    void TickRotors();
    void RebuildPortalLinks();
    void CheckRotorLanding(float fromX,float fromY,float toX,float toY);
    bool RotatingSolid(float px,float py) const;
    std::vector<int> rotorCells;
    std::vector<unsigned char> rotorBackground;
    float rotorTimer=1.5f;
    int attachedRotor=-1;
    void InitializeSnakes();
    void ActivateSnakeTrigger(int index);
    void TickSnakes();
    void CheckSnakeContact(float fromX,float fromY,float toX,float toY);
    void InitializePlatforms();
    void TickPlatforms();
    bool StaticSolid(int tx,int ty) const;
    bool PlatformOccupies(float px,float py,int ignored=-1) const;
    bool PlatformBlocksJump(int dx,int dy) const;
    void CheckPlatformLanding(float fromX,float fromY,float toX,float toY);
    void AttachPlatform(int index,float brickX,float brickY,int approachX,int approachY);
    int attachedPlatform=-1;
    void InitializeMonkeys();
    void ActivateMonkeyTrigger(int index);
    void AddMonkeys(unsigned count,float centerX);
    void TickMonkeys();
    void TickPause(float dt);
    void TickMapPopup(float dt);
    void TickResultClose(float dt);
    void CheckMonkeyContact(float fromX,float fromY,float toX,float toY);
    unsigned Random(unsigned limit);
    std::vector<unsigned char> monkeyTriggers;
    std::uint32_t randomState=1;
    void InitializeLightBalls();
    void ActivateLightTrigger(int index);
    void SaveLightCheckpoint();
    void TickLightBalls();
    void CheckLightContact(float fromX,float fromY,float toX,float toY);
    void InitializeSpikes();
    void TickSpikes();
    void CheckSpikeContact(float fromX,float fromY,float toX,float toY);
    void InitializeActors();
    void TickActors();
    bool ActorWall(int tx,int ty) const;
    void CheckActorContact(float fromX,float fromY,float toX,float toY);
    bool EnterCell(int tx, int ty);
    void LeaveCell(int index);
    void TickMechanisms();
    void UpdateLava();
    void StopAtWall(int tx, int ty);
    void Stop();
    std::vector<int> portalLinks;
    std::vector<float> timerWalls, bounces;
    float accumulator=0;
    float targetX=0,targetY=0;
    bool moving=false;
    int queuedX=0,queuedY=0;
    float swipeTimeout=0;
    float skipMovementTime=0;
    int enteredCell=-1,supportTimerCell=-1;
    float cannonTimer=1.0f;
    float fishTimer=2.0f;
    float fishRetractTimer=0,fishShotVolume=0;
};
}
