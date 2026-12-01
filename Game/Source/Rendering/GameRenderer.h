#pragma once
#include "Gameplay/GameSession.h"
#include <d2d1_2.h>
#include <dwrite_2.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <map>
#include <deque>
#include "UI/UiLayout.h"

namespace Tomb {
class GameRenderer {
public:
    void Initialize(ID2D1DeviceContext1* context, IDWriteFactory2* text,
                    IWICImagingFactory2* imaging, const std::wstring& content);
    void Release();
    HRESULT Render(const GameSession& game, float width, float height,
                   const D2D1_MATRIX_3X2_F& orientation);
    size_t CachedTextures() const { return images.size(); }
    size_t DecodedSprites() const { return decoded.size(); }
    unsigned SourceDecodes() const { return sourceDecodes; }
    const std::vector<std::wstring>& MissingTextures() const { return missing; }
    const std::vector<UiPlacement>& UiPlacements() const { return uiPlacements; }
private:
    void Label(const std::wstring& text, float x, float y, float size, D2D1_COLOR_F color,float lineSpacing=1);
    float TextWidth(const std::wstring& text,float size) const;
    float TextHeight(const std::wstring& text,float size,float lineSpacing) const;
    UiRect TextBounds(const std::wstring& text,float x,float y,float size,float lineSpacing) const;
    void Menu(const GameSession& game,float width,float height);
    void Hud(const GameSession& game,float width,float height,D2D1_COLOR_F activeColor);
    void EnergyPopup(const GameSession& game,float width,float height);
    void LevelNotice(const GameSession& game,float width,float height);
    void TutorialOverlay(const GameSession& game,float width,float height);
    void IntroductionOverlay(const GameSession& game,float width,float height);
    void Roulette(const GameSession& game,float width,float height);
    void RewardStars(const GameSession& game,float width,float height);
    void RewardUnlock(const GameSession& game,float width,float height);
    void StageMap(const GameSession& game,float width,float height);
    void Shop(const GameSession& game,float width,float height);
    void MainShopScreen(const GameSession& game,float width,float height);
    void RecordUi(UiPlacement item);
    void UiPanel(const UiElement* items,size_t count,const GameSession& game,
                 float width,float height,D2D1_COLOR_F activeColor,int stageNumber=0);
    void Sprite(const std::wstring& name, float centerX, float centerY, float cell,
                D2D1_COLOR_F tint, float rotation = 0, float flipX = 1, float flipY = 1);
    void Wall(const GameSession& game, int x, int y, float px, float py, float cell, D2D1_COLOR_F color);
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> Bitmap(const std::wstring& name, D2D1_COLOR_F tint);
    Microsoft::WRL::ComPtr<ID2D1DeviceContext1> dc;
    Microsoft::WRL::ComPtr<IDWriteFactory2> textFactory;
    Microsoft::WRL::ComPtr<IWICImagingFactory2> imageFactory;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
    std::map<std::wstring,Microsoft::WRL::ComPtr<ID2D1Bitmap1>> images;
    std::deque<std::wstring> imageOrder;
    struct SpritePixels {UINT width=0,height=0;std::vector<unsigned char> bytes;};
    std::map<std::wstring,SpritePixels> decoded;
    std::deque<std::wstring> decodedOrder;
    unsigned sourceDecodes=0;
    std::map<int,Microsoft::WRL::ComPtr<IDWriteTextFormat>> fonts;
    std::wstring content;
    std::vector<std::wstring> missing;
    unsigned fontFamily=0;
    std::vector<UiPlacement> uiPlacements;
    bool uiClipActive=false;
    UiRect uiClip;
};
}
