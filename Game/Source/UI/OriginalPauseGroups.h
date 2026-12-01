#pragma once
namespace Tomb {
inline int PauseAnimationGroup(int id) {
    switch(id) {
    case 3544:case 3572:case 3777:case 3810:case 4123:case 4270:return 0;
    case 3384:case 3413:case 3503:case 3731:case 4049:case 4099:case 4208:case 4250:case 4324:case 4493:return 1;
    case 3408:case 3410:case 3429:case 3653:case 3706:case 3773:case 4093:case 4134:case 4203:case 4249:return 2;
    default:return -1;
    }
}
}
