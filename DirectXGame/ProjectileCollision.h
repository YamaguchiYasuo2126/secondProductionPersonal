#pragma once

#include <cmath>
#include <optional>

namespace ProjectileCollision {

// 高さを使わない衝突計算用の平面座標。単位はワールド単位。
struct XZ {
	float x;
	float z;
};

// 1フレーム内で互いに直線移動する2つの円が最初に触れる割合を返す。
// 戻り値は区間内の時刻 0～1、命中なしは nullopt。combinedRadius は両者の半径の和。
inline std::optional<float> FirstHitFraction(
	XZ projectileStart, XZ projectileEnd, XZ targetStart, XZ targetEnd, float combinedRadius)
{
	// 敵の移動を矢から差し引き、敵が原点で静止している相対移動へ変換する。
	const float startX = projectileStart.x - targetStart.x;
	const float startZ = projectileStart.z - targetStart.z;
	const float deltaX = (projectileEnd.x - projectileStart.x) - (targetEnd.x - targetStart.x);
	const float deltaZ = (projectileEnd.z - projectileStart.z) - (targetEnd.z - targetStart.z);
	// 距離の二乗=半径の和の二乗となる時刻を、二次方程式 a*t*t+b*t+c=0 で解く。
	const float c = startX * startX + startZ * startZ - combinedRadius * combinedRadius;
	// 開始時点ですでに重なっていれば、最初の命中時刻は0。
	if (c <= 0.0f) { return 0.0f; }
	const float a = deltaX * deltaX + deltaZ * deltaZ;
	// 相対移動がなく、開始時にも重なっていなければ命中しない。
	if (a <= 0.0f) { return std::nullopt; }
	const float b = 2.0f * (startX * deltaX + startZ * deltaZ);
	// 判別式が負なら接触なし。実数解のうち最初に円へ入る時刻を選ぶ。
	const float discriminant = b * b - 4.0f * a * c;
	if (discriminant < 0.0f) { return std::nullopt; }
	const float hit = (-b - std::sqrt(discriminant)) / (2.0f * a);
	// 今回のフレームの移動区間に含まれる解だけを採用する。
	if (hit < 0.0f || hit > 1.0f) { return std::nullopt; }
	return hit;
}

} // namespace ProjectileCollision
