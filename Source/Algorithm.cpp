#include "Algorithm.hpp"

#pragma warning(disable:4464)

namespace Util {
	float GetEasingRatio(float ratio) noexcept {
		float DeltaTime = 1.f / 60.f;
		return (1.f - std::powf(ratio, 60.f * DeltaTime));
	}
}