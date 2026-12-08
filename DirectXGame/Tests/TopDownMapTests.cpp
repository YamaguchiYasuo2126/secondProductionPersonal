#include "../TopDownMap.h"

#include <cassert>
#include <cmath>

int main()
{
	TopDownMap map;
	map.Load("Resources/maps/rooms/topdown_room.tmj");

	assert(map.Width() == 25);
	assert(map.Height() == 25);
	assert(std::abs(map.SpawnX()) < 0.001f);
	assert(std::abs(map.SpawnZ()) < 0.001f);
	assert(map.HasFloor(12, 12));
	assert(!map.CollidesWithWall(map.SpawnX(), map.SpawnZ()));
	for (const TopDownMap::EnemySpawn& spawn : map.EnemySpawns())
	{
		assert(!map.CollidesWithSolid(spawn.x, spawn.z, TopDownMap::kPlayerRadius));
	}

	// 壁の中心、側面、角のそれぞれでプレイヤーの円形判定を確認する。
	assert(map.IsWall(9, 11));
	assert(map.CollidesWithWall(-12.0f, 4.0f));
	assert(map.CollidesWithSolid(-12.0f, 4.0f, 0.4f));
	assert(!map.CollidesWithSolid(0.0f, 0.0f, 0.4f));
	assert(map.CollidesWithWall(-9.61f, 4.0f));
	assert(!map.CollidesWithWall(-9.59f, 4.0f));
	assert(map.CollidesWithWall(-9.75f, 6.25f));
	assert(!map.CollidesWithWall(-9.70f, 6.30f));

	// 外周の壁とマップ外も通行できない。
	assert(map.CollidesWithWall(-28.0f, 0.0f));
	assert(map.IsWall(-1, 0));
	assert(map.CollidesWithWall(49.8f, 0.0f));

	// Tiled で床・壁・スポーンを編集した別サイズの部屋も同じ読み込み処理で反映する。
	TopDownMap editedMap;
	editedMap.Load("Tests/fixtures/topdown_room_small.tmj");
	assert(editedMap.Width() == 5 && editedMap.Height() == 5);
	assert(editedMap.HasFloor(2, 2));
	assert(!editedMap.HasFloor(3, 2));
	assert(editedMap.IsWall(1, 2));
	assert(std::abs(editedMap.SpawnX() - 4.0f) < 0.001f);
	assert(std::abs(editedMap.SpawnZ() - 4.0f) < 0.001f);
	assert(editedMap.CollidesWithWall(-4.0f, 0.0f));
	assert(editedMap.CollidesWithWall(4.0f, 0.0f));
	assert(!editedMap.CollidesWithWall(editedMap.SpawnX(), editedMap.SpawnZ()));
	assert(editedMap.EnemySpawns().size() == 1);
	assert(std::abs(editedMap.EnemySpawns()[0].x) < 0.001f);
	assert(std::abs(editedMap.EnemySpawns()[0].z - 4.0f) < 0.001f);
	assert(!editedMap.IsSolidAt(0.0f, 0.0f));
	assert(editedMap.IsSolidAt(-4.0f, 0.0f)); // 壁
	assert(editedMap.HasWallAt(-4.0f, 0.0f));
	assert(!editedMap.HasWallAt(4.0f, 0.0f)); // 床なしでは壁エフェクトを出さない
	assert(!editedMap.HasWallAt(10.0f, 0.0f)); // マップ外も区別する
	assert(!editedMap.HasWallAt(0.0f, 0.0f));
	assert(editedMap.IsSolidAt(4.0f, 0.0f));  // 床のないマス
	assert(!editedMap.IsSolidAt(9.9f, 0.0f));
	assert(editedMap.IsSolidAt(10.0f, 0.0f)); // マップ外
	assert(editedMap.IsSolidAt(0.0f, -10.1f));
	assert(editedMap.SegmentHitsSolid(-8.0f, 0.0f, 0.0f, 0.0f)); // 終点が空いていても途中の壁に当たる
	const auto wallHit = editedMap.FirstSolidHitFraction(-8.0f, 0.0f, 0.0f, 0.0f);
	assert(wallHit && std::abs(*wallHit - 0.25f) < 0.001f);
	assert(editedMap.HasWallAt(-8.0f + 8.0f * *wallHit, 0.0f));
	assert(editedMap.SegmentHitsSolid(0.0f, 4.0f, 12.0f, 4.0f)); // マップ外まで進む
	assert(!editedMap.SegmentHitsSolid(0.0f, 4.0f, 8.0f, 4.0f)); // 通路
	assert(!editedMap.FirstSolidHitFraction(0.0f, 4.0f, 8.0f, 4.0f));
	// 短い線分が壁の角を少しだけ横切る場合、一定間隔の点サンプルでは見落としていた。
	assert(editedMap.SegmentHitsSolid(-1.5f, 1.55f, -2.7f, 2.5f));
	assert(editedMap.SegmentHitsSolid(-2.7f, 2.5f, -1.5f, 1.55f));
	assert(!editedMap.SegmentHitsSolid(-1.5f, 2.05f, -2.7f, 2.05f));
	assert(!editedMap.FirstSolidHitFraction(0.0f, 0.0f, 0.0f, 0.0f));
	const auto negativeHit = editedMap.FirstSolidHitFraction(0.0f, 0.0f, -8.0f, 0.0f);
	assert(negativeHit && std::abs(*negativeHit - 0.25f) < 0.001f);
	assert(editedMap.HasWallAt(-8.0f * *negativeHit, 0.0f));
	for (const float direction : {-1.0f, 1.0f})
	{
		const auto vertical = editedMap.FirstSolidHitFraction(-4.0f, 4.0f * direction, -4.0f, -4.0f * direction);
		assert(vertical && std::abs(*vertical - 0.25f) < 0.001f);
		assert(editedMap.HasWallAt(-4.0f, 4.0f * direction - 8.0f * direction * *vertical));
	}
	assert(editedMap.SegmentHitsSolid(0.0f, 4.0f, -8.0f, -4.0f));
	assert(!editedMap.SegmentHitsSolid(0.0f, 0.0f, -8.0f, 8.0f));
}
