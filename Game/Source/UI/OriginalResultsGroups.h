#pragma once
namespace Tomb {
inline int ResultsAnimationGroup(int id) {
    switch(id) {
    case 3441:case 3506:case 3654:case 4082:case 4168:case 4170:case 4175:case 4531:case 4532:case 4533:case 4622:case 4645:case 4670:case 4676:case 4739:case 4777:return 0;
    case 3465:case 3478:case 3501:case 3570:case 3672:case 3830:case 3947:case 3965:case 3996:case 4048:case 4358:case 4364:case 4365:case 4390:return 1;
    case 3436:case 4015:case 4051:case 4350:return 2;
    default:return -1;
    }
}
}
