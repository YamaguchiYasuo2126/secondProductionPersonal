#include "../CircleGeometry.h"
#include "../TopDownMap.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <numbers>

namespace {
// 三角形の辺だけでなく面の内部も調べ、壁の角をまたぐ塗りつぶしを検出する。
void CheckVisible(const TopDownMap& map, float x, float z, float radius, float yaw, float halfAngle)
{
	const auto shape = BuildCircleGeometry(map, x, z, radius, yaw, halfAngle);
	assert(!shape.useOriginalModel && shape.perimeter.size() >= 2);
	for (const auto& point : shape.perimeter)
	{
		assert(std::hypot(point.x, point.forward) <= 1.00001f);
		assert(std::abs(std::atan2(point.x, point.forward)) <= halfAngle + 0.00001f);
	}
	for (std::size_t index = 1; index < shape.perimeter.size(); ++index)
	{
		const auto a = shape.perimeter[index - 1], b = shape.perimeter[index];
		for (int sample = 0; sample <= 12; ++sample)
		{
			const float t = sample / 12.0f;
			for (float radial : {0.1f, 0.5f, 0.99f, 1.0f})
			{
				const float localX = (a.x + (b.x - a.x) * t) * radius * radial;
				const float localZ = (a.forward + (b.forward - a.forward) * t) * radius * radial;
				const float toX = x + std::cos(yaw) * localX + std::sin(yaw) * localZ;
				const float toZ = z - std::sin(yaw) * localX + std::cos(yaw) * localZ;
				if (map.SegmentHitsSolid(x, z, toX, toZ))
				{
					std::cerr << "Occluded triangle: center=" << x << ',' << z << " radius=" << radius
						<< " yaw=" << yaw << " angle=" << halfAngle << " index=" << index
						<< " a=" << a.x << ',' << a.forward << " b=" << b.x << ',' << b.forward
						<< " sample=" << t << " radial=" << radial << " to=" << toX << ',' << toZ << '\n';
					assert(false);
				}
			}
		}
	}
}
}

int main()
{
	constexpr float pi = std::numbers::pi_v<float>;
	TopDownMap map;
	map.Load("Tests/fixtures/topdown_room_small.tmj");
	assert(BuildCircleGeometry(map, 0, 0, 0.5f, 0, pi).useOriginalModel);
	assert(BuildCircleGeometry(map, 0, 0, 0, 0, pi).perimeter.empty());
	assert(BuildCircleGeometry(map, -4, 0, 3, 0, pi).perimeter.empty());
	assert(BuildCircleGeometry(map, 4, 0, 3, 0, pi).perimeter.empty());
	const auto fan = BuildCircleGeometry(map, 0, 0, 1.4f, 0, 0.9599311f);
	assert(!fan.useOriginalModel && fan.perimeter.size() >= 13);
	for (const auto& point : fan.perimeter) { assert(point.forward > 0 && std::abs(std::hypot(point.x, point.forward) - 1) < 0.00001f); }
	CheckVisible(map, 0, 0, 6, 0, pi); // 壁と床のないタイルを両方切り取る。
	CheckVisible(map, -1.5f, 1.55f, 4, 0, pi); // 短い壁の角を横切る範囲。
	CheckVisible(map, 0, 6, 12, 0.7f, pi); // 外周とマップ外。
	for (float yaw : {0.0f, 0.5f, 1.57f, 3.14f, -2.4f})
	{
		CheckVisible(map, -1.5f, 1.55f, 3.4f, yaw, 0.9599311f);
	}
	std::cout << "PASS: circle/fan geometry, rotated sectors, wall corners, holes, map boundaries\n";
}
