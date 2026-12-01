#pragma once
namespace Tomb {
inline int SettingsAnimationGroup(int id) {
    switch(id) {
    case 3485:case 3660:case 3695:case 3888:case 3945:case 4233:return 0;
    case 3535:case 3537:case 3586:case 3683:case 3705:case 3712:case 3784:case 3894:case 3927:case 3931:case 3967:case 3981:case 4035:case 4077:case 4222:case 4308:case 4309:case 4340:case 4354:case 4367:case 4374:case 4395:case 4408:case 4473:case 4479:case 4515:case 4553:case 4572:case 4597:case 4599:case 4600:case 4634:case 4745:case 4779:return 1;
    case 3576:case 3616:case 3837:case 4400:return 2;
    case 3388:case 3447:case 3839:case 4351:return 3;
    case 3698:case 3935:case 4068:case 4235:return 4;
    case 4562:case 4583:case 4626:case 4761:return 5;
    case 3424:case 3482:case 4342:case 4450:return 6;
    default:return -1;
    }
}
}
