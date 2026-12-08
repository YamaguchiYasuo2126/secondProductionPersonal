#pragma once

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace MeleeCollision {

// 原点から前方へ広がる扇と、敵の円の接触。敵の半径も含めて扇の端を判定する。
inline bool SectorHitsCircle(float dx, float dz, float forwardX, float forwardZ,
	float range, float halfAngle, float radius)
{
	const float distanceSquared = dx * dx + dz * dz;
	if (distanceSquared <= radius * radius) { return true; }
	if (distanceSquared > (range + radius) * (range + radius)) { return false; }
	const float distance = std::sqrt(distanceSquared);
	const float dot = dx * forwardX + dz * forwardZ;
	if (dot >= distance * std::cos(halfAngle)) { return distance <= range + radius; }
	// 円の中心が扇の外側でも、境界の線分へ半径以内に近づいていれば当たる。
	const float cosine = std::cos(halfAngle);
	const float sine = std::sin(halfAngle);
	for (float sign : {-1.0f, 1.0f})
	{
		const float edgeX = forwardX * cosine + forwardZ * sine * sign;
		const float edgeZ = forwardZ * cosine - forwardX * sine * sign;
		const float projection = std::clamp(dx * edgeX + dz * edgeZ, 0.0f, range);
		const float differenceX = dx - edgeX * projection;
		const float differenceZ = dz - edgeZ * projection;
		if (differenceX * differenceX + differenceZ * differenceZ <= radius * radius) { return true; }
	}
	return false;
}

} // namespace MeleeCollision
