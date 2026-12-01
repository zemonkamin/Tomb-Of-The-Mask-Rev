#pragma once

namespace TombOfTheMask
{
inline bool PortraitOnly(bool phone81, bool universal, bool mobileDevice, bool touchInteraction)
{
    return phone81 || (universal && mobileDevice && touchInteraction);
}
} // namespace TombOfTheMask
