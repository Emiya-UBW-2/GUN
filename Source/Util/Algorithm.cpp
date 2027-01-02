#include "Algorithm.hpp"
#include "Enum.hpp"

#pragma warning(disable:4464)

namespace Util {
	float GetEasingRatio(float ratio) noexcept {
#if TRUE
		return 1.f - ratio;
#else
		return (1.f - std::powf(ratio, 60.f * DeltaTime));
#endif
	}
}