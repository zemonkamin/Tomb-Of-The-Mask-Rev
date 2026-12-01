#pragma once
namespace Tomb {
inline int StageInfoAnimationGroup(int id) {
    switch(id) {
    case 3592:case 3603:case 3609:case 3685:case 3713:case 3724:case 3780:case 3866:case 3895:case 3941:case 3949:case 3989:case 4012:case 4025:case 4140:case 4151:case 4425:case 4445:case 4482:return 0;
    case 3451:case 3467:case 3634:case 3691:case 3869:case 3986:case 4188:case 4201:case 4242:case 4291:return 1;
    default:return -1;
    }
}
}
