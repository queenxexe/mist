#pragma once
#include<Math.hpp>
#include<vector>

namespace V {
    struct Spline2D {
    public:
        glm::vec2 Evaluate(const float t);

        std::vector<glm::vec2> points;
    };
}