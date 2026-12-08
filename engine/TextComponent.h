#pragma once

#include <string>

#include "MathUtil.h"

namespace ECSEngine {

/**
 * Text drawn in screen space.
 */
struct TextComponent {
    std::string text;
    Point2D position;        // Top-left corner in window pixels
    unsigned int size = 32;  // Character size in pixels
};

}  // namespace ECSEngine
