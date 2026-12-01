#pragma once
namespace Tomb {
inline int EnergyAnimationGroup(int id) {
    switch(id) {
    case 3546:case 3561:case 3749:case 3803:case 3858:case 3930:case 3936:case 3960:case 4041:case 4063:case 4152:case 4285:case 4328:case 4608:case 4807:return 0;
    case 3457:case 3458:case 3614:case 3725:case 3789:case 3969:case 4058:case 4090:case 4313:case 4579:return 1;
    default:return -1;
    }
}
}
