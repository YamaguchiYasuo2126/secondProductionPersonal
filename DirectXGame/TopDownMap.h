#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// 見下ろしシーン専用のXZ平面マップ。
// Tiled の上の行ほど+Zに配置する。
class TopDownMap {
public:
	// 敵チップのマス中心から求めたワールド座標。高さは生成時にシーンが決める。
	struct EnemySpawn {
		float x = 0.0f;
		float z = 0.0f;
	};

	// Tiled の1マスに対応するワールド単位数。画像のピクセル数とは別。
	static constexpr float kTileSize = 4.0f;
	// プレイヤーが地形に当たる円の半径（ワールド単位）。
	static constexpr float kPlayerRadius = 0.40f;

	// 有限直交マップを読み込む。必須レイヤー不足や不正な配置は例外で知らせる。
	void Load(const std::string& path);
	// マップの寸法（マス数）。描画ループと一次元配列の添字計算に使う。
	int32_t Width() const { return width_; }
	int32_t Height() const { return height_; }
	// 範囲外は床なしとして返す。引数はワールド座標ではなくマス番号。
	bool HasFloor(int32_t column, int32_t row) const;
	// 範囲外は壁として扱う。床の有無は HasFloor と組み合わせて判定する。
	bool IsWall(int32_t column, int32_t row) const;
	// 列・行のマス中心を、マップ中央が原点のワールド座標へ変換する。
	float CellX(int32_t column) const;
	float CellZ(int32_t row) const;
	// PlayerSpawn ポイントから読み込んだ開始位置（ワールド単位）。
	float SpawnX() const { return spawnX_; }
	float SpawnZ() const { return spawnZ_; }
	// プレイヤー用半径で地形を調べる。壁・床なし・マップ外が対象。
	bool CollidesWithWall(float x, float z) const;
	// 指定半径の円と地形の衝突。プレイヤー以外の移動判定にも使える。
	bool CollidesWithSolid(float x, float z, float radius) const;
	// Enemies レイヤーの生成位置一覧。敵オブジェクト自体は所有しない。
	const std::vector<EnemySpawn>& EnemySpawns() const { return enemySpawns_; }
	// 矢など、半径を持たない物体が壁・床のないマス・マップ外にいるか。
	bool IsSolidAt(float x, float z) const;
	// マップ内に配置された実際の壁だけを調べる。床なし・マップ外は false。
	bool HasWallAt(float x, float z) const;
	// 区間内の最初の地形命中割合（0～1）を返す。命中なしは nullopt。
	std::optional<float> FirstSolidHitFraction(float startX, float startZ, float endX, float endZ) const;
	// 命中順が不要な場合に、区間が地形に当たるかだけを返す。
	bool SegmentHitsSolid(float startX, float startZ, float endX, float endZ) const;

private:
	// マップ寸法はマス数。以下の配列は row * width_ + column の順で格納する。
	int32_t width_ = 0;
	int32_t height_ = 0;
	// 各マスの床・壁の有無。タイル画像の種類は保持しない。
	std::vector<uint8_t> floors_;
	std::vector<uint8_t> walls_;
	// Tiled 読み込み時に確定した敵の初期配置。
	std::vector<EnemySpawn> enemySpawns_;
	float spawnX_ = 0.0f;
	float spawnZ_ = 0.0f;
};
