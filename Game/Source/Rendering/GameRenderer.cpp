#include "Rendering/GameRenderer.h"
#include "Gameplay/OriginalShield.h"
#include "Gameplay/OriginalPowerups.h"
#include "Gameplay/OriginalMasks.h"
#include "Rendering/OriginalVisuals.h"
#include "Rendering/OriginalHud.h"
#include "Rendering/OriginalFont.h"
#include "Rendering/OriginalSprites.h"
#include "UI/Localization.h"
#include "Core/OriginalCamera.h"
#include "Gameplay/TileRules.h"
#include "Gameplay/OriginalActors.h"
#include "Gameplay/OriginalTeeth.h"
#include "Gameplay/OriginalPlayerEffects.h"
#include "Gameplay/OriginalWind.h"
#include <algorithm>
#include <cmath>
#include <vector>

using Microsoft::WRL::ComPtr;
namespace Tomb {
namespace {
const auto yellow = D2D1::ColorF(1.0f, 246.0f / 255, 0.0f);
const auto white = D2D1::ColorF(D2D1::ColorF::White);
const auto green = D2D1::ColorF(0.0f, 1.0f, 210.0f / 255);
int Channel(float v) { return std::max(0, std::min(255, static_cast<int>(std::round(v * 255)))); }
D2D1_COLOR_F Color(const WorldColor& c){return D2D1::ColorF(c[0],c[1],c[2],c[3]);}
const OriginalFont::Glyph* FindGlyph(wchar_t code,unsigned preferred,unsigned& family) {
    if(code==160)code=L' ';
    for(unsigned i=0;i<3;++i) {
        family=(preferred+i)%3;
        const auto& f=OriginalFont::Families[family];
        const auto end=f.glyphs+f.count;
        const auto glyph=std::lower_bound(f.glyphs,end,static_cast<unsigned>(code),
            [](const OriginalFont::Glyph& g,unsigned c){return g.code<c;});
        if(glyph!=end&&glyph->code==static_cast<unsigned>(code))return glyph;
    }
    return FindGlyph(L'?',preferred,family);
}
}
void GameRenderer::Initialize(ID2D1DeviceContext1* context, IDWriteFactory2* text,
                              IWICImagingFactory2* imaging, const std::wstring& path) {
    Release();
    dc = context;
    textFactory = text;
    imageFactory = imaging;
    content = path;
    dc->CreateSolidColorBrush(white, &brush);
}
void GameRenderer::Release() {
    images.clear();imageOrder.clear();decoded.clear();decodedOrder.clear();fonts.clear();missing.clear();brush.Reset();
    sourceDecodes=0;
    dc.Reset();textFactory.Reset();imageFactory.Reset();
}
ComPtr<ID2D1Bitmap1> GameRenderer::Bitmap(const std::wstring& name, D2D1_COLOR_F color) {
    const unsigned r = Channel(color.r), g = Channel(color.g), b = Channel(color.b);
    const std::wstring key = name + L":" + std::to_wstring((r << 16) | (g << 8) | b);
    auto found = images.find(key);
    if (found != images.end()) return found->second;
    ComPtr<ID2D1Bitmap1> bitmap;
    auto source=decoded.find(name);
    if(source==decoded.end()) {
        ++sourceDecodes;
        SpritePixels pixels;
        ComPtr<IWICBitmapDecoder> decoder;ComPtr<IWICBitmapFrameDecode> frame;ComPtr<IWICFormatConverter> converter;
        HRESULT hr=imageFactory->CreateDecoderFromFilename((content+L"\\Sprites\\"+name+L".png").c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder);
        if(SUCCEEDED(hr))hr=decoder->GetFrame(0,&frame);
        if(SUCCEEDED(hr))hr=imageFactory->CreateFormatConverter(&converter);
        if(SUCCEEDED(hr))hr=converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom);
        if(SUCCEEDED(hr))hr=converter->GetSize(&pixels.width,&pixels.height);
        if(SUCCEEDED(hr)&&pixels.width&&pixels.height&&pixels.width<=4096&&pixels.height<=4096) {
            pixels.bytes.resize(pixels.width*pixels.height*4);
            if(FAILED(converter->CopyPixels(nullptr,pixels.width*4,static_cast<UINT>(pixels.bytes.size()),pixels.bytes.data())))pixels.bytes.clear();
        }
        if(decoded.size()>=256){decoded.erase(decodedOrder.front());decodedOrder.pop_front();}
        source=decoded.insert(std::make_pair(name,std::move(pixels))).first;decodedOrder.push_back(name);
    }
    if(!source->second.bytes.empty()) {
            // Retain uncoloured pixels so changing a native colour clock does
            // not decode the same PNG again for every new RGB cache key.
            auto pixels=source->second.bytes;const UINT width=source->second.width,height=source->second.height;
            for (size_t i = 0; i < pixels.size(); i += 4) {
                pixels[i] = static_cast<unsigned char>((pixels[i] * b + 127) / 255);
                pixels[i + 1] = static_cast<unsigned char>((pixels[i + 1] * g + 127) / 255);
                pixels[i + 2] = static_cast<unsigned char>((pixels[i + 2] * r + 127) / 255);
            }
            const auto properties = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
            dc->CreateBitmap(D2D1::SizeU(width,height), pixels.data(), width * 4, properties, &bitmap);
    }
    if (images.size() >= 256) { images.erase(imageOrder.front());imageOrder.pop_front(); }
    images[key] = bitmap;
    if (!bitmap) missing.push_back(name);
    imageOrder.push_back(key);
    return bitmap;
}
void GameRenderer::Sprite(const std::wstring& name, float cx, float cy, float cell,
                           D2D1_COLOR_F tint, float rotation, float flipX, float flipY) {
    auto bitmap = Bitmap(name,tint);
    if (!bitmap) return;
    const auto pixels = bitmap->GetPixelSize();
    const float width = pixels.width * cell / 12, height = pixels.height * cell / 12;
    float pivotX=.5f,pivotY=.5f;
    for(const auto& pivot:OriginalSprites::Pivots)if(name==pivot.name){pivotX=pivot.x;pivotY=pivot.y;break;}
    D2D1_MATRIX_3X2_F previous;
    dc->GetTransform(&previous);
    const auto center = D2D1::Point2F(cx,cy);
    dc->SetTransform(D2D1::Matrix3x2F::Scale(flipX,flipY,center) *
        D2D1::Matrix3x2F::Rotation(rotation,center) * previous);
    dc->DrawBitmap(bitmap.Get(),D2D1::RectF(cx-width*pivotX,cy-height*(1-pivotY),cx+width*(1-pivotX),cy+height*pivotY),
                   tint.a,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    dc->SetTransform(previous);
}
void GameRenderer::Label(const std::wstring& value,float x,float y,float size,D2D1_COLOR_F color,float lineSpacing) {
    using namespace OriginalFont;
    // Label size is visible capital height; bearings/advance remain in the
    // original 64-unit em. This keeps UI positioning independent of top padding.
    const auto& primary=Families[fontFamily];
    const float start=x,baselineOffset=primary.capTop*size/primary.capHeight;
    float baseline=y+baselineOffset;
    for(wchar_t code:value) {
        if(code==L'\n'){x=start;baseline+=primary.lineSpacing*size/primary.capHeight*lineSpacing;continue;}
        if(code==L'\r')continue;
        unsigned family=0;
        const auto glyph=FindGlyph(code,fontFamily,family);
        const auto& face=Families[family];
        const float scale=size/face.capHeight;
        auto bitmap=Bitmap(face.prefix+std::to_wstring(glyph->code),color);
        if(bitmap&&glyph->code!=L' ') {
            const float left=x+glyph->left*scale,top=baseline-glyph->top*scale;
            dc->DrawBitmap(bitmap.Get(),D2D1::RectF(left,top,left+glyph->width*scale,top+glyph->height*scale),
                color.a,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
        }
        x+=glyph->advance*scale;
    }
}
float GameRenderer::TextHeight(const std::wstring& value,float size,float lineSpacing) const {
    const auto& primary=OriginalFont::Families[fontFamily];
    return size+std::count(value.begin(),value.end(),L'\n')*primary.lineSpacing*size/primary.capHeight*lineSpacing;
}
UiRect GameRenderer::TextBounds(const std::wstring& value,float x,float y,float size,float lineSpacing) const {
    const auto& primary=OriginalFont::Families[fontFamily];
    const float start=x;float baseline=y+primary.capTop*size/primary.capHeight;
    UiRect bounds={x,y,x,y};bool first=true;
    for(const auto code:value) {
        if(code==L'\n'){x=start;baseline+=primary.lineSpacing*size/primary.capHeight*lineSpacing;continue;}
        if(code==L'\r')continue;
        unsigned family=0;const auto glyph=FindGlyph(code,fontFamily,family);
        const float scale=size/OriginalFont::Families[family].capHeight;
        if(code!=L' ') {
            const float left=x+glyph->left*scale,top=baseline-glyph->top*scale;
            const UiRect box={left,top,left+glyph->width*scale,top+glyph->height*scale};
            if(first){bounds=box;first=false;}
            else {bounds.left=std::min(bounds.left,box.left);bounds.top=std::min(bounds.top,box.top);
                bounds.right=std::max(bounds.right,box.right);bounds.bottom=std::max(bounds.bottom,box.bottom);}
        }
        x+=glyph->advance*scale;
    }
    return bounds;
}
float GameRenderer::TextWidth(const std::wstring& value,float size) const {
    float width=0,result=0;
    for(wchar_t code:value) {
        if(code==L'\n'){result=std::max(result,width);width=0;continue;}
        if(code==L'\r')continue;
        unsigned family=0;const auto glyph=FindGlyph(code,fontFamily,family);
        width+=glyph->advance*size/OriginalFont::Families[family].capHeight;
    }
    return std::max(result,width);
}
void GameRenderer::Wall(const GameSession& game,int x,int y,float px,float py,float cell,D2D1_COLOR_F color) {
    const auto tile=game.Tile(x,y);
    const int style = tile==114?8:tile==BonusWallTile?7:tile==98?6:tile==8?5:((game.stage-1)/10)%5;
    if(tile==98)color=game.PowerupActive(2)?Color(WorldColor(OriginalWorldColors::Freeze)):Color(game.worldColors.Spikes());
    if(tile==8)color=green;
    for (int q = 0; q < 4; ++q) {
        const int sx = (q%2) ? 1 : -1, sy = (q/2) ? 1 : -1;
        const bool horizontal = IsWall(game.Tile(x+sx,y));
        const bool vertical = IsWall(game.Tile(x,y+sy));
        const bool diagonal = IsWall(game.Tile(x+sx,y+sy));
        if (horizontal && vertical && diagonal) continue;
        int kind;
        if (!horizontal && !vertical) kind = q;
        else if (horizontal && vertical) kind = 4+q;
        else if (horizontal) kind = sy < 0 ? 8 : 11;
        else kind = sx < 0 ? 9 : 10;
        const auto& set = OriginalVisuals::Walls[style][kind];
        const unsigned variant = (static_cast<unsigned>(x*17+y*31+q*13)) % set.count;
        Sprite(set.names[variant],px+cell*(q%2?.75f:.25f),py+cell*(q/2?.75f:.25f),cell,color);
    }
}
HRESULT GameRenderer::Render(const GameSession& game,float width,float height,const D2D1_MATRIX_3X2_F& orientation) {
    if (!dc || !brush || width <= 0 || height <= 0) return E_FAIL;
    uiPlacements.clear();
    uiClipActive=false;
    dc->BeginDraw();
    dc->SetTransform(orientation);
    dc->Clear(D2D1::ColorF(D2D1::ColorF::Black));
    const auto language=LanguageIndex(game.language);
    fontFamily=language==7||language==8?1:language==9?2:0;
    if (game.state == State::Menu) {
        Menu(game,width,height);
        EnergyPopup(game,width,height);
        return dc->EndDraw();
    }
    if(game.state==State::StageMap){StageMap(game,width,height);return dc->EndDraw();}
    if(game.state==State::ArcadeMenu) {
        if(game.shopPopup&&game.shopEmbedded){MainShopScreen(game,width,height);return dc->EndDraw();}
        UiPanel(OriginalHud::ArcadeMenu,sizeof(OriginalHud::ArcadeMenu)/sizeof(UiElement),game,width,height,yellow);
        EnergyPopup(game,width,height);return dc->EndDraw();
    }
    const auto frozen=D2D1::ColorF(OriginalPowerups::FreezeColor,OriginalPowerups::FreezeColor,OriginalPowerups::FreezeColor);
    const auto wallColor=Color(game.worldColors.Wall()),dotColor=Color(game.worldColors.Dot()),lavaColor=Color(game.worldColors.Lava());
    // Original game camera: orthographic size 1.42; one tile is 0.12 world units.
    const float cell = height / (2.0f * OriginalOrthographicSize(width,height) / .12f);
    const float visibleX = width/cell, visibleY = height/cell;
    const float cameraX = game.cameraX+.5f-visibleX*.5f;
    const float cameraY = game.cameraY+.5f-visibleY*.5f;
    const float offsetX = -cameraX*cell;
    const float offsetY = -cameraY*cell;
    dc->PushAxisAlignedClip(D2D1::RectF(0,0,width,height),D2D1_ANTIALIAS_MODE_ALIASED);
    auto drawTile=[&](int x,int y) {
            const auto tile = game.Tile(x,y);
            const float px = offsetX+x*cell, py = offsetY+y*cell, cx=px+cell/2, cy=py+cell/2;
            if (IsWall(tile)) Wall(game,x,y,px,py,cell,wallColor);
            else if (tile==19 || tile==4) Sprite((tile==19?L"Coin_":L"Star_anim_")+
                std::to_wstring(1+static_cast<int>(game.elapsed*10)%4),cx,cy,cell,dotColor);
            else if (tile==31) {
                brush->SetColor(dotColor);
                dc->FillRectangle(D2D1::RectF(cx-cell/12,cy-cell/12,cx+cell/12,cy+cell/12),brush.Get());
            } else if(tile>=145&&tile<=148) {
                Sprite(OriginalPowerups::Frames[tile-145][static_cast<unsigned>(game.elapsed*10)%4],cx,cy,cell,dotColor);
            } else if (PortalGroup(tile)>=0) {
                // All portals share the same animation; groups determine pairing, not tint.
                Sprite(L"Portal_"+std::to_wstring(1+static_cast<int>(game.elapsed*10)%11),cx,cy,cell,wallColor);
            } else if (tile==56 || tile==57 || tile==68 || tile==69) {
                const int frame = game.BounceCooldown(y*game.width+x)>0 ? 2 : 1;
                Sprite(L"Tramplin_"+std::to_wstring(frame),cx,cy,cell,wallColor,0,
                       tile==57||tile==69?-1.0f:1.0f,tile==56||tile==57?-1.0f:1.0f);
            } else if (tile==2) Sprite(L"Exit_"+std::to_wstring(1+static_cast<int>(game.elapsed*10)%3),cx,cy,cell,yellow);
            else if(tile==6)Sprite(L"Secret_room_1",cx,cy,cell,yellow);
            else if(tile==43)Sprite(L"Ice",cx,cy,cell,yellow);
            else if (tile==121) {
                const auto remaining = game.TimerRemaining(y*game.width+x);
                Sprite(remaining>0?L"Timer_wall_0":L"Timer_wall_"+std::to_wstring(1+static_cast<int>(game.elapsed/.08f)%10),
                       cx,cy,cell,remaining>0?dotColor:wallColor);
            } else if (tile==7 || tile==12) {
                brush->SetColor(tile==7?D2D1::ColorF(.73f,.73f,.73f):wallColor);
                dc->DrawRectangle(D2D1::RectF(px+1,py+1,px+cell-1,py+cell-1),brush.Get(),std::max(1.0f,cell/12));
            }
    };
    for (int y=std::max(0,static_cast<int>(cameraY)-1);y<std::min(game.height,static_cast<int>(cameraY+visibleY)+2);++y) {
        for (int x=std::max(0,static_cast<int>(cameraX)-1);x<std::min(game.width,static_cast<int>(cameraX+visibleX)+2);++x) {
            const int rotor=game.CellRotor(y*game.width+x);
            if(rotor>=0&&game.rotors[rotor].rotating)continue;
            drawTile(x,y);
        }
    }
    for(const auto& rotor:game.rotors) {
        const float cx=offsetX+(rotor.x+.5f)*cell,cy=offsetY+(rotor.y+.5f)*cell;
        if(rotor.rotating) {
            D2D1_MATRIX_3X2_F previous;dc->GetTransform(&previous);
            dc->SetTransform(D2D1::Matrix3x2F::Rotation(rotor.Angle(),D2D1::Point2F(cx,cy))*previous);
            for(const auto& tile:rotor.tiles)drawTile(tile.index%game.width,tile.index/game.width);
            dc->SetTransform(previous);
        }
        Sprite(OriginalActors::RotorIcon,cx,cy,cell,wallColor,rotor.turns*90.0f+rotor.Angle(),float(rotor.direction));
    }
    for(const auto& point:game.magnetPickups) {
        const float cx=offsetX+(point.x+.5f)*cell,cy=offsetY+(point.y+.5f)*cell;
        if(point.tile==19)Sprite(L"Coin_"+std::to_wstring(1+static_cast<unsigned>(game.elapsed*10)%4),cx,cy,cell,dotColor);
        else {brush->SetColor(dotColor);dc->FillRectangle(D2D1::RectF(cx-cell/12,cy-cell/12,cx+cell/12,cy+cell/12),brush.Get());}
    }
    for(const auto& platform:game.platforms)for(const auto& brick:platform.bricks)
        Sprite(OriginalActors::PlatformFrames[platform.frame],offsetX+(platform.x+brick.x+.5f)*cell,
            offsetY+(platform.y+brick.y+.5f)*cell,cell,wallColor);
    // Original WindParticle is layer 3; the player, snakes and enemies are
    // above it. Draw the streaks before those sprites so they stay readable.
    if(game.wind.active)for(const auto& particle:game.wind.particles) {
        auto tint=D2D1::ColorF(particle.color[0],particle.color[1],particle.color[2],particle.opacity);
        Sprite(OriginalWind::Sprite,offsetX+(game.wind.x+.5f+particle.x/.12f)*cell,
            offsetY+(game.wind.y+.5f+particle.y/.12f)*cell,cell,tint,0,1,particle.length);
    }
    for(const auto& snake:game.snakes)if(snake.active&&snake.alive&&snake.delay<=0) {
        auto bitmap=Bitmap(L"Snake",game.PowerupActive(2)?frozen:green);
        if(!bitmap)continue;
        const auto pixels=bitmap->GetPixelSize();
        for(size_t i=0;i<snake.gaps.size();++i)if(snake.gaps[i]&&snake.path>i&&snake.path-23<i+1) {
            const float px=offsetX+(snake.originX+.5f+snake.dx*(i+.5f))*cell;
            const float py=offsetY+(snake.originY+.5f+snake.dy*(i+.5f))*cell;
            const float sourceX=float(pixels.width)-(snake.path-float(i)+1)*12;
            const float sourceY=float(pixels.height)-(snake.frame+1)*12;
            D2D1_MATRIX_3X2_F previous;dc->GetTransform(&previous);
            const auto center=D2D1::Point2F(px,py);
            dc->SetTransform(D2D1::Matrix3x2F::Scale(float(snake.dx?snake.dx:-snake.dy),1,center)*
                D2D1::Matrix3x2F::Rotation(snake.dy?-90.0f:0,center)*previous);
            dc->DrawBitmap(bitmap.Get(),D2D1::RectF(px,py-cell*.5f,px+cell,py+cell*.5f),1,
                D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR,D2D1::RectF(sourceX,sourceY,sourceX+12,sourceY+12));
            dc->SetTransform(previous);
        }
    }
    for(const auto& trap:game.teeth)if(trap.alive)Sprite(OriginalTeeth::Frames[trap.frame],
        offsetX+(trap.x+.5f)*cell,offsetY+(trap.y+.5f)*cell,cell,game.PowerupActive(2)?frozen:green,0,float(trap.direction));
    for(const auto& actor:game.actors) {
        if(!actor.alive)continue;
        const wchar_t* frame=nullptr;
        D2D1_COLOR_F tint=green;
        if(actor.kind==ActorKind::Bat) {
            const unsigned count=sizeof(OriginalActors::BatFrames)/sizeof(*OriginalActors::BatFrames);
            frame=OriginalActors::BatFrames[static_cast<unsigned>(actor.animationTime*OriginalActors::BatAnimationRate)%count];
        } else if(actor.kind==ActorKind::Cannon) {
            frame=OriginalActors::CannonFrames[actor.delay>0?1:0];
            tint=actor.delay>0?green:wallColor;
        } else if(actor.kind==ActorKind::Fish) {
            frame=actor.attacking?OriginalActors::FishAttackFrames[actor.frame]:OriginalActors::FishIdleFrames[actor.frame];
            tint=actor.attacking?green:wallColor;
        } else frame=OriginalActors::BulletFrames[0];
        const float rotation=(actor.dy? (actor.dy>0?90.0f:-90.0f):0)+actor.rotation;
        const float flip=actor.dx<0?-1.0f:1.0f;
        if(game.PowerupActive(2)&&actor.kind==ActorKind::Bat)tint=frozen;
        Sprite(frame,offsetX+(actor.x+.5f)*cell,offsetY+(actor.y+.5f)*cell,cell,tint,rotation,flip);
    }
    for(const auto& ball:game.lightBalls)if(ball.alive) {
        const auto tint=ball.active?lavaColor:wallColor;
        const auto frame=ball.active&&ball.cooldown<=0?
            OriginalActors::LightBallActive[static_cast<unsigned>(ball.animation*10)%3]:OriginalActors::LightBallIdle[0];
        Sprite(frame,offsetX+(ball.x+.5f)*cell,offsetY+(ball.y+.5f)*cell,cell,tint);
    }
    for(const auto& monkey:game.monkeys)if(monkey.alive) {
        const auto frames=monkey.phase==4?OriginalActors::MonkeyAttackFrames:OriginalActors::MonkeyIdleFrames;
        Sprite(frames[static_cast<unsigned>(monkey.animation*10)%8],offsetX+(monkey.x+.5f)*cell,
            offsetY+(monkey.y+.5f)*cell,cell,green);
    }
    for(const auto& rock:game.rocks)if(rock.alive)Sprite(OriginalActors::RockFrame,
        offsetX+(rock.x+.5f)*cell,offsetY+(rock.y+.5f)*cell,cell,green);
    for(const auto& trap:game.spikeTraps)if(trap.phase>0) {
        Sprite(OriginalActors::SpikeFrames[trap.Frame()],offsetX+(trap.x+.5f)*cell,
            offsetY+(trap.y+.5f)*cell,cell,green,trap.dy?(trap.dy>0?90.0f:-90.0f):0,trap.dx<0?-1.0f:1.0f);
    }
    if(game.BonusKind()==1)Sprite(OriginalWind::EoloFrames[unsigned(std::fmod(game.bonusEoloAge,OriginalWind::EoloDuration)*10)%16],
        offsetX+(game.ArcadeLaneLeft()+6.5f)*cell,offsetY+(game.bonusEoloY+.5f)*cell,cell,wallColor,-180);
    if (game.lavaSpeedByte>0) {
        const float top=offsetY+game.lavaY*cell;
        if (top<height) {
            brush->SetColor(lavaColor);
            dc->FillRectangle(D2D1::RectF(0,std::max(top,0.0f),width,height),brush.Get());
        }
    }
    for(const auto& trail:game.playerTrails) {
        if(trail.length<=0)continue;
        const float px=trail.attached?game.x:trail.x,py=trail.attached?game.y:trail.y;
        const float cx=offsetX+(px+.5f)*cell,cy=offsetY+(py+.5f)*cell;
        Sprite(L"Hero_jump_trail",cx,cy,cell,yellow,-trail.rotation,trail.scaleX,trail.length*100);
        if(trail.length>.06f)Sprite(L"Hero_jump_trail_1",cx,cy,cell,yellow,-trail.rotation,trail.scaleX,(trail.length-.06f)*100);
    }
    for(const auto& effect:game.playerEffects) {
        if(effect.attached&&!game.playerAnimation.visible)continue;
        const auto& clip=OriginalPlayerEffects::Clips[int(effect.kind)];
        // SpriteEffect disables the renderer at the end of its clip even when
        // the pooled object remains alive for destroyTimeAfterStart.
        if(effect.age+.000001f>=clip.count/clip.rate)continue;
        const unsigned frame=std::min(clip.count-1,unsigned(effect.age*clip.rate+.00001f));
        const float px=effect.attached?game.x:effect.x,py=effect.attached?game.y:effect.y;
        const float angle=effect.attached?game.playerAnimation.rotation:effect.rotation;
        const float scale=effect.attached?game.playerAnimation.scaleX:effect.scaleX;
        auto tint=effect.kind==PlayerEffectKind::Landing?wallColor:yellow;
        if(effect.kind==PlayerEffectKind::BulletBang||effect.kind==PlayerEffectKind::CannonShot)tint=green;
        if(effect.kind==PlayerEffectKind::IceDestroy&&effect.frozen)tint=frozen;
        if(effect.kind==PlayerEffectKind::PowerupGlow)tint=dotColor;
        Sprite(clip.frames[frame],offsetX+(px+.5f)*cell,offsetY+(py+.5f)*cell,cell,tint,-angle,scale);
    }
    for(const auto& particle:game.worldParticles.particles) {
        float rgba[4];WorldParticles::Color(particle,rgba);
        const float px=offsetX+(particle.x+.5f)*cell,py=offsetY+(particle.y+.5f)*cell;
        const float side=particle.size/.12f*cell;
        if(px+side<0||px-side>width||py+side<0||py-side>height||rgba[3]<=0)continue;
        D2D1_MATRIX_3X2_F previous;dc->GetTransform(&previous);
        dc->SetTransform(D2D1::Matrix3x2F::Rotation(-particle.rotation,D2D1::Point2F(px,py))*previous);
        brush->SetColor(D2D1::ColorF(rgba[0],rgba[1],rgba[2],rgba[3]));
        dc->FillRectangle(D2D1::RectF(px-side*.5f,py-side*.5f,px+side*.5f,py+side*.5f),brush.Get());
        dc->SetTransform(previous);
    }
    const auto& player=game.playerAnimation;
    if(player.visible&&game.state!=State::Dead&&game.state!=State::Complete) {
        auto color=D2D1::ColorF(player.color[0],player.color[1],player.color[2],player.Blinking()?1:player.opacity);
        Sprite(player.Sprite(game.activeMask),offsetX+(game.x+.5f)*cell,offsetY+(game.y+.5f)*cell,
            cell,color,-player.rotation,player.scaleX);
    }
    if(player.visible&&game.state!=State::Dead&&game.state!=State::Complete&&game.shieldRemaining>0)Sprite(OriginalShield::Frames[static_cast<unsigned>(game.shieldAge*OriginalShield::AnimationRate)%2],
        offsetX+(game.x+.5f)*cell,offsetY+(game.y+.5f)*cell,cell,D2D1::ColorF(1,1,1));
    dc->PopAxisAlignedClip();
    Hud(game,width,height,wallColor);
    return dc->EndDraw();
}
}
