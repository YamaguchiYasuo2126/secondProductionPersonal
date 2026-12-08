#include "TopDownMap.h"

#include "ThirdParty/nlohmann/json.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>

using json = nlohmann::json;

namespace {

// GID の上位ビットに付く反転・回転情報を取り除くためのマスク。
constexpr uint32_t kTiledFlipFlags = 0xE0000000u;
// 描画用メモリと地形判定の負荷を抑えるための最大マス数。
constexpr int32_t kMaxCells = 4096;

// JSON のタイル配列を検証し、空=0 / 配置あり=1 の判定データへ変換する。
std::vector<uint8_t> ReadTileLayer(const json& layer, int32_t width, int32_t height,
                                   const std::string& path)
{
	if (layer.value("x", 0) != 0 || layer.value("y", 0) != 0 ||
		layer.value("width", width) != width || layer.value("height", height) != height ||
		!layer.contains("data") || !layer["data"].is_array() ||
		layer["data"].size() != static_cast<size_t>(width) * height)
	{
		throw std::runtime_error("Top-down tile layer must be a finite CSV array matching the map size: " + path);
	}

	std::vector<uint8_t> cells(static_cast<size_t>(width) * height);
	for (size_t index = 0; index < cells.size(); ++index)
	{
		const uint32_t gid = layer["data"][index].get<uint32_t>() & ~kTiledFlipFlags;
		cells[index] = gid == 0 ? 0u : 1u;
	}
	return cells;
}

} // namespace

void TopDownMap::Load(const std::string& path)
{
	std::ifstream file(path);
	if (!file)
	{
		throw std::runtime_error("Top-down Tiled map could not be opened: " + path);
	}

	json map;
	file >> map;
	if (map.value("orientation", "") != "orthogonal" || map.value("infinite", false))
	{
		throw std::runtime_error("Top-down map must be a finite orthogonal Tiled map: " + path);
	}

	const int32_t width = map.at("width").get<int32_t>();
	const int32_t height = map.at("height").get<int32_t>();
	const int32_t tileWidth = map.at("tilewidth").get<int32_t>();
	const int32_t tileHeight = map.at("tileheight").get<int32_t>();
	if (width <= 0 || height <= 0 || tileWidth <= 0 || tileHeight <= 0 ||
		static_cast<int64_t>(width) * height > kMaxCells)
	{
		throw std::runtime_error("Top-down map has an unsupported size: " + path);
	}
	// タイルセットの登録順が変わっても、敵チップの GID を読み取れるようにする。
	uint32_t walkEnemyGid = 0;
	if (map.contains("tilesets"))
	{
		for (const json& tileset : map["tilesets"])
		{
			if (std::filesystem::path(tileset.value("source", "")).filename() == "topdown-enemies.tsj")
			{
				walkEnemyGid = tileset.at("firstgid").get<uint32_t>();
			}
		}
	}

	// 読み込み済みフラグで必須レイヤーの不足と重複を検出する。Enemies は任意。
	bool foundFloor = false;
	bool foundWalls = false;
	bool foundEnemies = false;
	bool foundSpawn = false;
	std::vector<uint8_t> floors;
	std::vector<uint8_t> walls;
	std::vector<EnemySpawn> enemySpawns;
	float spawnX = 0.0f;
	float spawnZ = 0.0f;

	// グループ内に置かれたレイヤーも再帰的に処理する。
	std::function<void(const json&)> readLayers = [&](const json& layers)
	{
		for (const json& layer : layers)
		{
			const std::string type = layer.value("type", "");
			const std::string name = layer.value("name", "");
			if (type == "group")
			{
				readLayers(layer.at("layers"));
			}
			else if (type == "tilelayer" && name == "Floor")
			{
				if (foundFloor)
				{
					throw std::runtime_error("Top-down map has multiple Floor layers: " + path);
				}
				floors = ReadTileLayer(layer, width, height, path);
				foundFloor = true;
			}
			else if (type == "tilelayer" && name == "CollisionSolid")
			{
				if (foundWalls)
				{
					throw std::runtime_error("Top-down map has multiple CollisionSolid layers: " + path);
				}
				walls = ReadTileLayer(layer, width, height, path);
				foundWalls = true;
			}
			else if (type == "tilelayer" && name == "Enemies")
			{
				if (foundEnemies || walkEnemyGid == 0)
				{
					throw std::runtime_error("Top-down Enemies layer needs the topdown-enemies tileset: " + path);
				}
				ReadTileLayer(layer, width, height, path); // 配列とレイヤー寸法を検証する。
				for (size_t index = 0; index < layer["data"].size(); ++index)
				{
					const uint32_t gid = layer["data"][index].get<uint32_t>() & ~kTiledFlipFlags;
					if (gid == 0) { continue; }
					if (gid != walkEnemyGid)
					{
						throw std::runtime_error("Unsupported top-down enemy tile: " + path);
					}
					// 一次元の配置配列から行・列を戻し、マップ中央基準のマス中心を求める。
					const int32_t column = static_cast<int32_t>(index % width);
					const int32_t row = static_cast<int32_t>(index / width);
					enemySpawns.push_back({
						(column - (width - 1) * 0.5f) * kTileSize,
						((height - 1) * 0.5f - row) * kTileSize});
				}
				foundEnemies = true;
			}
			else if (type == "objectgroup" && name == "Spawns")
			{
				for (const json& object : layer.at("objects"))
				{
					std::string objectType = object.value("type", "");
					if (objectType.empty())
					{
						objectType = object.value("class", "");
					}
					if (objectType != "PlayerSpawn")
					{
						continue;
					}
					if (foundSpawn || !object.value("point", false))
					{
						throw std::runtime_error("Top-down map needs one PlayerSpawn point: " + path);
					}
					// Tiled の右向き X と下向き Y を、右向き X と上向き Z へ変換する。
					const float pixelX = object.at("x").get<float>();
					const float pixelY = object.at("y").get<float>();
					spawnX = (pixelX / tileWidth - width * 0.5f) * kTileSize;
					spawnZ = (height * 0.5f - pixelY / tileHeight) * kTileSize;
					foundSpawn = true;
				}
			}
		}
	};
	readLayers(map.at("layers"));

	if (!foundFloor || !foundWalls || !foundSpawn)
	{
		throw std::runtime_error("Top-down map needs Floor, CollisionSolid, and PlayerSpawn: " + path);
	}

	// レイヤーを読み終えてからメンバーへ移し、生成位置が通行可能かを検証する。
	width_ = width;
	height_ = height;
	floors_ = std::move(floors);
	walls_ = std::move(walls);
	enemySpawns_ = std::move(enemySpawns);
	spawnX_ = spawnX;
	spawnZ_ = spawnZ;
	if (CollidesWithWall(spawnX_, spawnZ_))
	{
		throw std::runtime_error("PlayerSpawn overlaps a wall or has no floor: " + path);
	}
	for (const EnemySpawn& enemy : enemySpawns_)
	{
		if (CollidesWithSolid(enemy.x, enemy.z, kPlayerRadius))
		{
			throw std::runtime_error("WalkEnemy overlaps a wall or has no floor: " + path);
		}
	}
}

bool TopDownMap::HasFloor(int32_t column, int32_t row) const
{
	return column >= 0 && column < width_ && row >= 0 && row < height_ &&
		floors_[static_cast<size_t>(row) * width_ + column] != 0;
}

bool TopDownMap::IsWall(int32_t column, int32_t row) const
{
	if (column < 0 || column >= width_ || row < 0 || row >= height_)
	{
		return true;
	}
	return walls_[static_cast<size_t>(row) * width_ + column] != 0;
}

float TopDownMap::CellX(int32_t column) const
{
	return (column - (width_ - 1) * 0.5f) * kTileSize;
}

float TopDownMap::CellZ(int32_t row) const
{
	return ((height_ - 1) * 0.5f - row) * kTileSize;
}

bool TopDownMap::CollidesWithWall(float x, float z) const
{
	return CollidesWithSolid(x, z, kPlayerRadius);
}

bool TopDownMap::CollidesWithSolid(float x, float z, float radius) const
{
	// 床のないマスとマップ外も通行不可にする。
	const float halfWidth = width_ * kTileSize * 0.5f;
	const float halfHeight = height_ * kTileSize * 0.5f;
	if (x - radius < -halfWidth || x + radius > halfWidth ||
		z - radius < -halfHeight || z + radius > halfHeight)
	{
		return true;
	}

	constexpr float kHalfTile = kTileSize * 0.5f;
	for (int32_t row = 0; row < height_; ++row)
	{
		for (int32_t column = 0; column < width_; ++column)
		{
			if (HasFloor(column, row) && !IsWall(column, row))
			{
				continue;
			}
			const float wallX = CellX(column);
			const float wallZ = CellZ(row);
			// 壁の矩形上で円の中心に最も近い点を求め、半径内なら衝突とする。
			const float nearestX = std::clamp(x, wallX - kHalfTile, wallX + kHalfTile);
			const float nearestZ = std::clamp(z, wallZ - kHalfTile, wallZ + kHalfTile);
			const float differenceX = x - nearestX;
			const float differenceZ = z - nearestZ;
			if (differenceX * differenceX + differenceZ * differenceZ < radius * radius)
			{
				return true;
			}
		}
	}
	return false;
}

bool TopDownMap::IsSolidAt(float x, float z) const
{
	// 負の座標も正しいマスに対応させるため、整数化前に floor で切り下げる。
	const int32_t column = static_cast<int32_t>(std::floor(x / kTileSize + width_ * 0.5f));
	const int32_t row = static_cast<int32_t>(std::floor(height_ * 0.5f - z / kTileSize));
	return !HasFloor(column, row) || IsWall(column, row);
}

bool TopDownMap::HasWallAt(float x, float z) const
{
	const int32_t column = static_cast<int32_t>(std::floor(x / kTileSize + width_ * 0.5f));
	const int32_t row = static_cast<int32_t>(std::floor(height_ * 0.5f - z / kTileSize));
	return column >= 0 && column < width_ && row >= 0 && row < height_ && IsWall(column, row);
}

std::optional<float> TopDownMap::FirstSolidHitFraction(float startX, float startZ, float endX, float endZ) const
{
	if (IsSolidAt(startX, startZ))
	{
		return 0.0f;
	}
	const float differenceX = endX - startX;
	const float differenceZ = endZ - startZ;
	const float distance = std::sqrt(differenceX * differenceX + differenceZ * differenceZ);
	if (distance <= 0.0f) { return std::nullopt; }
	// DDAで線分が通過するマスを順にたどる。壁の角を0.5単位未満だけ横切る場合も見落とさない。
	const double gridX = static_cast<double>(startX) / kTileSize + width_ * 0.5;
	const double gridRow = height_ * 0.5 - static_cast<double>(startZ) / kTileSize;
	const double dx = static_cast<double>(differenceX) / kTileSize;
	const double dr = -static_cast<double>(differenceZ) / kTileSize;
	int32_t column = static_cast<int32_t>(std::floor(gridX));
	int32_t row = static_cast<int32_t>(std::floor(gridRow));
	const int32_t stepX = dx > 0 ? 1 : dx < 0 ? -1 : 0;
	const int32_t stepRow = dr > 0 ? 1 : dr < 0 ? -1 : 0;
	const double infinity = (std::numeric_limits<double>::infinity)();
	const double deltaX = stepX == 0 ? infinity : 1.0 / std::abs(dx);
	const double deltaRow = stepRow == 0 ? infinity : 1.0 / std::abs(dr);
	double nextX = stepX > 0 ? (column + 1.0 - gridX) / dx : stepX < 0 ? (gridX - column) / -dx : infinity;
	double nextRow = stepRow > 0 ? (row + 1.0 - gridRow) / dr : stepRow < 0 ? (gridRow - row) / -dr : infinity;
	for (int32_t crossed = 0; crossed <= width_ + height_ + 2; ++crossed)
	{
		const double ratio = (std::min)(nextX, nextRow);
		if (ratio > 1.0) { break; }
		// 角をちょうど通るときは両軸を同時に進め、通過先の対角マスを調べる。
		const bool crossX = nextX <= nextRow;
		const bool crossRow = nextRow <= nextX;
		if (crossX) { column += stepX; nextX += deltaX; }
		if (crossRow) { row += stepRow; nextRow += deltaRow; }
		if (!HasFloor(column, row) || IsWall(column, row))
		{
			if (ratio >= 1.0) { return IsSolidAt(endX, endZ) ? std::optional<float>{1.0f} : std::nullopt; }
			// HasWallAtによる命中演出の分類が境界の丸めで反転しないよう、衝突セル内へ微小量だけ寄せる。
			const double exit = (std::min)({nextX, nextRow, 1.0});
			const double inside = ratio + (std::min)(0.0001 / distance, (exit - ratio) * 0.5);
			return static_cast<float>(inside);
		}
	}
	return std::nullopt;
}

bool TopDownMap::SegmentHitsSolid(float startX, float startZ, float endX, float endZ) const
{
	return FirstSolidHitFraction(startX, startZ, endX, endZ).has_value();
}
