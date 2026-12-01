#pragma once
namespace Tomb {
// Internal runtime marker for a normal brick rendered with wallBonusPrefab.
// Packed section GIDs and the original files are unchanged.
static const unsigned char BonusWallTile=149;
inline int PortalGroup(unsigned char tile) {
    if (tile >= 49 && tile <= 55) return tile - 49;
    if (tile >= 61 && tile <= 67) return tile - 61;
    return -1;
}
inline bool BounceDirection(unsigned char tile, int& dx, int& dy) {
    // LevelLoader.AddOthersTiles uses Unity y-up; map rows use y-down.
    int sx = 0, sy = 0;
    switch (tile) {
    case 68: sx = 1; sy = -1; break;
    case 69: sx = -1; sy = -1; break;
    case 56: sx = 1; sy = 1; break;
    case 57: sx = -1; sy = 1; break;
    default: return false;
    }
    if (dy == 0) { dx = 0; dy = sy; }
    else { dx = sx; dy = 0; }
    return true;
}
inline bool IsWall(unsigned char t) {
    // LevelLoader.IsTileWall: (1 << t) & 0x128, plus 98 and 114.
    return t == 3 || t == 5 || t == 8 || t == 98 || t == 114 || t==BonusWallTile;
}
}
