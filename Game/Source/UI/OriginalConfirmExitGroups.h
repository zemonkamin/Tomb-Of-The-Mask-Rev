#pragma once
namespace Tomb {
inline int ConfirmExitAnimationGroup(int id) {
    switch(id) {
    case 3377:case 3591:case 3686:case 3774:case 4020:case 4083:case 4186:case 4475:case 4517:return 0;
    case 3453:case 3599:case 3974:case 4153:case 4253:case 4428:return 1;
    default:return -1;
    }
}
}
