#pragma once
#include <vector>

class TopDownMap;

// XZ平面の可視範囲。点は中心・半径・向きに対するローカル座標（外周半径1）。
struct CircleGeometry {
	struct Point { float x; float forward; };
	bool useOriginalModel = false;
	std::vector<Point> perimeter;
};

// 円・扇形を地形の見通しで切り取る。GPUに依存せず、描画と判定の整合をテストできる。
CircleGeometry BuildCircleGeometry(const TopDownMap& map, float centerX, float centerZ,
	float radius, float yaw, float halfAngle);
