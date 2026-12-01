#pragma once
namespace Tomb {
inline int DefeatAnimationGroup(int id) {
    switch(id) {
    case 3781:case 4059:case 4219:case 4228:case 4505:case 4570:case 4674:return 0;
    case 3471:case 3510:case 3673:case 3879:case 4113:case 4241:case 4246:case 4281:case 4413:case 4654:case 4738:case 4780:return 1;
    case 3617:case 4056:case 4284:case 4675:case 4748:return 2;
    default:return -1;
    }
}
}
