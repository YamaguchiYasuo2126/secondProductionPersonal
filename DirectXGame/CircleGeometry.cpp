#include "CircleGeometry.h"
#include "TopDownMap.h"
#include <algorithm>
#include <cmath>
#include <numbers>

CircleGeometry BuildCircleGeometry(const TopDownMap& map, float centerX, float centerZ,
	float radius, float yaw, float halfAngle)
{
	CircleGeometry result;
	if (radius <= 0.0f || map.IsSolidAt(centerX, centerZ)) { return result; }
	constexpr float pi = std::numbers::pi_v<float>;
	halfAngle = std::clamp(halfAngle, 0.001f, pi);
	std::vector<float> angles;
	const int divisions = (std::max)(12, static_cast<int>(std::ceil(halfAngle * 64.0f / pi)));
	for (int index = 0; index <= divisions; ++index)
	{
		angles.push_back(-halfAngle + 2.0f * halfAngle * static_cast<float>(index) / divisions);
	}
	const auto addAngle = [&](float angle)
	{
		angle = std::remainder(angle - yaw, 2.0f * pi);
		if (angle >= -halfAngle && angle <= halfAngle) { angles.push_back(angle); }
	};
	const float halfTile = TopDownMap::kTileSize * 0.5f;
	const int left = (std::max)(-1, static_cast<int>(std::floor((centerX - radius) / TopDownMap::kTileSize + map.Width() * 0.5f)));
	const int right = (std::min)(map.Width(), static_cast<int>(std::floor((centerX + radius) / TopDownMap::kTileSize + map.Width() * 0.5f)));
	const int top = (std::max)(-1, static_cast<int>(std::floor(map.Height() * 0.5f - (centerZ + radius) / TopDownMap::kTileSize)));
	const int bottom = (std::min)(map.Height(), static_cast<int>(std::floor(map.Height() * 0.5f - (centerZ - radius) / TopDownMap::kTileSize)));
	bool obstructed = false;
	for (int row = top; row <= bottom; ++row)
	{
		for (int column = left; column <= right; ++column)
		{
			if (map.HasFloor(column, row) && !map.IsWall(column, row)) { continue; }
			const float x = map.CellX(column), z = map.CellZ(row);
			const float nearestX = std::clamp(centerX, x - halfTile, x + halfTile);
			const float nearestZ = std::clamp(centerZ, z - halfTile, z + halfTile);
			if (std::hypot(nearestX - centerX, nearestZ - centerZ) > radius) { continue; }
			obstructed = true;
			// 壁の角の両側へも光線を置き、単純な等角度分割で壁の裏をつないでしまうのを防ぐ。
			for (float signX : {-1.0f, 1.0f})
			{
				for (float signZ : {-1.0f, 1.0f})
				{
					const float angle = std::atan2(x + signX * halfTile - centerX, z + signZ * halfTile - centerZ);
					addAngle(angle - 0.0001f); addAngle(angle); addAngle(angle + 0.0001f);
				}
			}
		}
	}
	if (!obstructed && halfAngle >= pi - 0.0001f)
	{
		result.useOriginalModel = true; // 開けた床の円は制作されたcircle.objをそのまま描く。
		return result;
	}
	std::sort(angles.begin(), angles.end());
	angles.erase(std::unique(angles.begin(), angles.end()), angles.end());
	for (float angle : angles)
	{
		float visible = 1.0f;
		// 角を厳密に通る1本だけが壁の先へ抜けると、隣との三角形が壁内へ食い込む。
		// ごく近い両側も調べて短い側を採用し、その境界を安全な床側へ寄せる。
		for (float offset : {-0.000001f, 0.0f, 0.000001f})
		{
			const float dx = std::sin(yaw + angle + offset), dz = std::cos(yaw + angle + offset);
			const auto wall = map.FirstSolidHitFraction(centerX, centerZ, centerX + dx * radius, centerZ + dz * radius);
			if (wall) { visible = (std::min)(visible, (std::max)(0.0f, *wall - 0.001f / radius)); }
		}
		result.perimeter.push_back({std::sin(angle) * visible, std::cos(angle) * visible});
	}
	return result;
}
