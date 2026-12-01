#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalMasks.h"
#include "UI/Localization.h"
#include <iterator>
#include <limits>

namespace Tomb {
void GameSession::PreparePickups() {
    scoreMultiplier=PlayerLevel();
    ProcessSectionPickups(cells,width,height,false);
}
void GameSession::ProcessSectionPickups(std::vector<unsigned char>& tiles,int columns,int rows,bool powerups,bool bonus) {
    float chance=bonus?.30f:.05f;
    const auto& mask=OriginalMasks::Catalog[activeMask>=0&&activeMask<16?activeMask:0];
    for(unsigned i=0;i<mask.featureCount;++i)if(mask.features[i].type==1)chance*=1+mask.features[i].value*.01f;
    // Match the original bottom-up traversal. The packed GID 19 is a candidate,
    // not a guaranteed coin: failed rolls become dots, while GID 31 stays a dot.
    std::vector<int> candidates;
    for(int row=rows-1;row>=0;--row)for(int column=0;column<columns;++column) {
        auto& tile=tiles[row*columns+column];
        if(tile==19) {
            candidates.push_back(row*columns+column);
            if(dotsToCoinsCount>0)--dotsToCoinsCount;
            else if(Random(1000000)>=unsigned(chance*1000000))tile=31;
        } else if(tile==31&&dotsToCoinsCount>0){tile=19;--dotsToCoinsCount;}
    }
    if(powerups&&pendingArcadePowerup>0&&!candidates.empty()) {
        tiles[candidates[Random(unsigned(candidates.size()))]]=144+pendingArcadePowerup;
        pendingArcadePowerup=0;arcadePowerupInWorld=true;
    }
}
void GameSession::OpenShop(bool modal){shopPopup=true;coinsShopPopup=false;shopEmbedded=!modal&&(state==State::StageMap||state==State::ArcadeMenu);shopTab=0;shopOffset=0;shopFocusRequested=true;
    ++shopPresentationGeneration;shopElasticOffset=false;
    shopAnimationTime=shopMaskTime=0;maskUnlockAge.assign(16,-1);
    if(introductionStage==4){introductionStage=5;shopTab=1;shopFocusRequested=false;}
    sounds.push_back(L"uiPopup");}
bool GameSession::SelectShopTab(int tab) {
    if(!shopPopup||tab<0||tab>2)return false;
    ++shopPresentationGeneration;shopElasticOffset=false;
    shopTab=tab;shopOffset=0;shopFocusRequested=tab==0;return true;
}
int GameSession::PlayerLevel() const {
    for(int i=int(sizeof(OriginalMasks::LevelTargets)/sizeof(*OriginalMasks::LevelTargets))-1;i>=0;--i)
        if(allScore>=OriginalMasks::LevelTargets[i])return i+1;
    return 1;
}
float GameSession::PlayerLevelProgress() const {
    const int level=PlayerLevel(),maximum=int(sizeof(OriginalMasks::LevelTargets)/sizeof(*OriginalMasks::LevelTargets));
    if(level>=maximum)return 1;
    const auto start=OriginalMasks::LevelTargets[level-1],end=OriginalMasks::LevelTargets[level];
    return std::max(0.0f,std::min(1.0f,float(allScore-start)/float(end-start)));
}
bool GameSession::MaskPurchased(int index) const{return index>=0&&index<16&&(purchasedMasks&(1U<<index))!=0;}
bool GameSession::MaskUnlocked(int index) const {
    if(index<0||index>=16)return false;
    if(freePurchases)return true;
    const auto& mask=OriginalMasks::Catalog[index];
    return MaskPurchased(index)||(mask.unlockLevel>=0&&PlayerLevel()>=mask.unlockLevel);
}
bool GameSession::BuyOrSelectMask(int index) {
    if(!shopPopup||!CanSelectMask(index))return false;
    const auto& mask=OriginalMasks::Catalog[index];
    if(!MaskPurchased(index)) {
        if(!freePurchases)coins-=mask.cost;
        purchasedMasks|=1U<<index;sounds.push_back(L"uiBuy");
        maskUnlockAge[index]=0;
    }
    activeMask=index;return true;
}
bool GameSession::CanSelectMask(int index) const {
    if(index<0||index>=16||index==activeMask)return false;
    const auto& mask=OriginalMasks::Catalog[index];
    return freePurchases||MaskPurchased(index)||(mask.type==1&&MaskUnlocked(index)&&mask.cost>=0&&coins>=mask.cost);
}
std::wstring GameSession::MaskButtonText(int index) const {
    if(index<0||index>=16)return L"";
    const auto& mask=OriginalMasks::Catalog[index];
    if(index==activeMask)return Localized(L"str.btn.selected",language);
    if(MaskPurchased(index))return Localized(L"str.btn.select",language);
    if(freePurchases)return Localized(L"str.free",language);
    if(mask.type==3)return Localized(L"str.btn.subscribe",language);
    if(mask.type==2)return Localized(L"str.btn.gainFromRoulette",language);
    if(!MaskUnlocked(index))return LocalizedNumber(L"str.btn.unlocksAt",language,mask.unlockLevel);
    return LocalizedNumber(L"str.btn.buy.money",language,mask.cost);
}
}
