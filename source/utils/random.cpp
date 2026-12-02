#include "utils/random.h"

#include <algorithm>
#include <random>

namespace sdg::random {

	namespace {

		// Thread: Main
		std::mt19937& GetGenerator() {
			static std::mt19937 generator{std::random_device{}()};

			return generator;
		}

	}

	// Returns a uniform random value in the given range. Swapped bounds are accepted.
	float Range(float minimum, float maximum) {
		if (maximum < minimum) {
			std::swap(minimum, maximum);
		}

		return std::uniform_real_distribution<float>(minimum, maximum)(GetGenerator());
	}

	// Returns a uniform random integer in the given range, both bounds included. Swapped bounds are accepted.
	int Range(int minimum, int maximum) {
		if (maximum < minimum) {
			std::swap(minimum, maximum);
		}

		return std::uniform_int_distribution<int>(minimum, maximum)(GetGenerator());
	}

	// Returns true with the given probability in percent, [0, 100].
	bool RollChance(float percent) {
		return Range(0.0f, 100.0f) < percent;
	}

}
