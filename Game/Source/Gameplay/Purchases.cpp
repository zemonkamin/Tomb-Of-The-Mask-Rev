#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalStore.h"
#include <algorithm>
#include <limits>
#include <sstream>

namespace Tomb {
namespace {
int AddInventory(int value,int amount) {
    return int(std::min<std::int64_t>(std::numeric_limits<int>::max(),std::max(0,value)+std::int64_t(amount)));
}
}
void GameSession::EnableFreePurchases(){freePurchases=true;energy.refillCost=0;}
void GameSession::OpenStore(){
    if(shopPopup&&coinsShopPopup)return;
    // GameOverController.BtnMoreCoinsPressed reuses the embedded ShopPanel.
    if(!energyPopup&&(state==State::StageMap||state==State::ArcadeMenu)) {
        if(!shopPopup||!shopEmbedded)OpenShop();
        SelectShopTab(2);return;
    }
    ++shopPresentationGeneration;shopElasticOffset=false;
    shopPopup=coinsShopPopup=true;shopEmbedded=false;shopTab=2;shopOffset=0;shopFocusRequested=false;shopMaskTime=0;coinsShopUi.Open();
}
bool GameSession::ProductOwned(int index) const {
    return index==6?(purchaseEntitlements&2)!=0:index==7?(purchaseEntitlements&1)!=0:
        index>=9&&index<=11&&(purchaseEntitlements&4)!=0;
}
bool GameSession::ClaimProduct(int index) {
    if(index>=OriginalStore::Count||!CanClaimProduct(index))return false;
    const auto& product=OriginalStore::Products[index];
    if(index<6)coins=AddInventory(coins,product.amount);
    else if(index==6){purchaseEntitlements|=2;coinMultiplier=2;}
    else if(index==7)purchaseEntitlements|=1;
    else if(index==8){coins=AddInventory(coins,product.amount);freeSpins=AddInventory(freeSpins,5);}
    else {
        // Free permanent membership replaces recurring billing and expiration.
        purchaseEntitlements|=5;energy.unlimited=true;energy.SetCount(std::max(energy.count,energy.maximum));
        purchasedMasks|=(1U<<10)|(1U<<11)|(1U<<13)|(1U<<15);
        ApplyDailyPremium(energy.now);
    }
    sounds.push_back(L"uiBuy");return true;
}
bool GameSession::CanClaimProduct(int index) const {
    if(!freePurchases||index<0||index>12||ProductOwned(index))return false;
    if(index==12)return freeSpins>0;
    if(index<6)return coins<std::numeric_limits<int>::max();
    if(index==8)return coins<std::numeric_limits<int>::max()||freeSpins<std::numeric_limits<int>::max();
    return true;
}
void GameSession::ApplyDailyPremium(std::int64_t utcSeconds) {
    if((purchaseEntitlements&4)==0||utcSeconds<=0)return;
    const auto day=utcSeconds/86400;
    if(day<=premiumRewardDay)return;
    coins=AddInventory(coins,400);premiumRewardDay=day;
}
bool GameSession::RestoreFreePurchases() {
    if(!freePurchases)return false;
    purchaseEntitlements|=7;purchasedMasks|=0xffffU;coinMultiplier=2;
    energy.unlimited=true;energy.SetCount(std::max(energy.count,energy.maximum));
    ApplyDailyPremium(energy.now);sounds.push_back(L"uiBuy");return true;
}
bool GameSession::OpenFreeChest() {
    if(!freePurchases||freeSpins<1)return false;
    --freeSpins;
    missions.Increment(7,1);
    // Local instant claims use the original 2:5:3 mask/coins/shield weights.
    const unsigned reward=Random(10);
    if(reward<2&&purchasedMasks!=0xffffU) {
        for(int index=1;index<16;++index)if(!MaskPurchased(index)){purchasedMasks|=1U<<index;break;}
    } else if(reward<7)coins=AddInventory(coins,25*(8+int(Random(5))));
    else shields=AddInventory(shields,1);
    sounds.push_back(L"resultWon");return true;
}
std::wstring GameSession::SerializePurchases() const {
    return L"1 "+std::to_wstring(purchaseEntitlements&7)+L" "+std::to_wstring(freeSpins)+L" "+std::to_wstring(premiumRewardDay);
}
bool GameSession::RestorePurchases(const std::wstring& value) {
    std::wistringstream input(value);int version=0,spins=0;unsigned flags=0;std::int64_t day=0;
    if(!(input>>version>>flags>>spins>>day)||version!=1||flags>7||spins<0||day<0)return false;
    input>>std::ws;if(!input.eof())return false;
    purchaseEntitlements=flags;freeSpins=spins;premiumRewardDay=day;coinMultiplier=(flags&2)?2:1;
    energy.unlimited=(flags&4)!=0;
    if(energy.unlimited){energy.SetCount(std::max(energy.count,energy.maximum));purchasedMasks|=(1U<<10)|(1U<<11)|(1U<<13)|(1U<<15);}
    return true;
}
}
