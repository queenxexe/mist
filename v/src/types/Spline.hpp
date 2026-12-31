#pragma once
#include<Math.hpp>
#include<vector>

namespace V {
	template<typename T>
	struct Spline {
	public:
		// p0 and p[size() - 1] may be duplicated points when calculating to be the control points
		T Evaluate(const float t) {
			const size_t last = points.size() - 1;
			
			if (points.empty())
				return T();

			if (points.size() == 1 || t <= 0.0f)
				return points[0];

			if (t >= 1.0f)
				return points[last];

			if (points.size() == 2)
				return points[0] + (points[1] - points[0]) * t;

			const float scaled = t * static_cast<float>(last);
			const size_t segment = static_cast<size_t>(scaled);
			
			const T p0 = points[segment == 0 ? 0 : segment - 1];
			const T p1 = points[segment];
			const T p2 = points[segment + 1];
			const T p3 = points[segment + 2 <= last ? segment + 2 : last];

			const float u = scaled - static_cast<float>(segment);
			const float u2 = u * u;
			const float u3 = u2 * u;

			return 0.5f * (
				2.0f * p1 +
				(p2 - p0) * u +
				(2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * u2 +
				(-p0 + 3.0f * p1 - 3.0f * p2 + p3) * u3
			);
		}

		std::vector<T> points;
	};
}