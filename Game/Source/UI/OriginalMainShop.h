#pragma once
// Generated from the embedded ShopPanelController and GameOverController.
namespace Tomb { namespace OriginalMainShop {
static const int TabsButtons[3]={3729,3513,4440};
static const int TabsLines[3]={4227,4470,4026};
inline int TabsIndex(int id){switch(id){
case 3495:case 3636:case 3729:case 3917:case 4054:case 4227:return 0;
case 3513:case 3593:case 4007:case 4086:case 4319:case 4470:return 1;
case 4026:case 4067:case 4149:case 4197:case 4206:case 4440:return 2;
default:return -1;}}
inline bool TabsContent(int id){switch(id){
case 3495:case 3593:case 3636:case 3917:case 4007:case 4054:case 4067:case 4086:case 4149:case 4197:case 4206:case 4319:return true;
default:return false;}}
static const int FooterButtons[3]={4045,4261,3464};
inline int FooterIndex(int id){switch(id){
case 3517:case 3600:case 3788:case 3939:case 4003:case 4045:case 4447:case 4499:return 0;
case 3402:case 3580:case 3588:case 3883:case 4261:return 1;
case 3464:case 3505:case 4330:case 4420:case 4497:return 2;
default:return -1;}}
inline bool FooterContent(int id){switch(id){
case 3402:case 3505:case 3517:case 3580:case 3588:case 3600:case 3788:case 3883:case 3939:case 4003:case 4330:case 4420:case 4447:case 4497:case 4499:return true;
default:return false;}}
inline bool Offer(int id){switch(id){
case 3844:case 3555:case 4318:case 3915:case 4510:case 4078:case 3977:case 4111:case 4393:case 4209:case 3700:case 4158:case 4244:case 4125:case 3633:case 4033:return true;
default:return false;}}
} }
