#pragma once

#include <cmath>

namespace sdg {

	// Vector of three floats, laid out like `NiPoint3` and `NiVector3`.
	struct Vector3 {
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
	};

	inline Vector3 operator+(const Vector3& left, const Vector3& right) {
		return {left.x + right.x, left.y + right.y, left.z + right.z};
	}

	inline Vector3 operator-(const Vector3& left, const Vector3& right) {
		return {left.x - right.x, left.y - right.y, left.z - right.z};
	}

	inline Vector3 operator*(const Vector3& vector, float factor) {
		return {vector.x * factor, vector.y * factor, vector.z * factor};
	}

	inline float Dot(const Vector3& left, const Vector3& right) {
		return left.x * right.x + left.y * right.y + left.z * right.z;
	}

	inline float Length(const Vector3& vector) {
		return std::sqrt(Dot(vector, vector));
	}

	// Returns the vector scaled to unit length, or a zero vector for a zero-length input.
	inline Vector3 Normalize(const Vector3& vector) {
		const float length = Length(vector);

		if (length <= 0.0f) {
			return {};
		}

		return vector * (1.0f / length);
	}

}
