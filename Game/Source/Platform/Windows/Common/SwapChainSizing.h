#pragma once
#include <cmath>
#include <algorithm>

namespace DX
{
inline unsigned CompositionPixels(float logicalSize, float compositionScale)
{
    // A fractional XAML extent must not leave an uncovered physical-pixel
    // edge. Use the same integer size for the buffer and its viewport.
    return static_cast<unsigned>((std::max)(1.f, std::ceil(logicalSize * compositionScale)));
}
inline float CompositionInverseScale(float logicalSize, unsigned pixels, float compositionScale)
{
    return logicalSize > 0 ? logicalSize / pixels : 1 / compositionScale;
}
} // namespace DX
