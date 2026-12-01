#pragma once
namespace Tomb { namespace OriginalShopTabs {
static const int Buttons[3]={4276,4333,3399};
static const int Lines[3]={3528,3923,3911};
static const wchar_t* const Normal=L"Button";
static const float NormalBorder[4]={10.00000000f,10.00000000f,10.00000000f,10.00000000f};
static const wchar_t* const Selected=L"Button_tap";
static const float SelectedBorder[4]={10.00000000f,10.00000000f,10.00000000f,10.00000000f};
static const float SelectedContentY=-3.0f;
inline int Index(int id){switch(id){
case 3479:case 3528:case 3943:case 3984:case 4276:case 4369:return 0;
case 3923:case 4225:case 4332:case 4333:case 4385:case 4467:return 1;
case 3399:case 3911:case 4212:case 4267:case 4361:case 4417:return 2;
default:return -1;}}
inline bool Content(int id){switch(id){
case 3479:case 3943:case 3984:case 4212:case 4225:case 4267:case 4332:case 4361:case 4369:case 4385:case 4417:case 4467:return true;
default:return false;}}
} }
