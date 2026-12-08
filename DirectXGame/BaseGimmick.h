#pragma once

#include "AABB.h"

class Player;

// ステージギミック共通の基底クラス
class BaseGimmick
{
public:
	virtual ~BaseGimmick() = default;

	// 各ギミックの移動や有効時間を更新する。旧 XY ステージ由来のインターフェース。
	virtual void Update() = 0;
	// ギミックの見た目を描画する。
	virtual void Draw() = 0;
	// プレイヤーやほかの物体との接触に使う軸に平行な判定範囲。
	virtual AABB GetAABB() const = 0;
	// 描画範囲の判定用。見た目が接触判定より大きい場合は派生クラスで変更する。
	virtual AABB GetDrawAABB() const { return GetAABB(); }
	// 接触時の反応を派生クラスに任せる。現在の見下ろしシーンでは未使用。
	virtual void OnPlayerCollision(Player* player) = 0;
	// 消滅済み・無効化済みのギミックを処理対象から外すための状態。
	virtual bool IsActive() const = 0;
	// 接触イベントだけでなく、移動を遮る地形として扱うかを返す。
	virtual bool IsSolid() const = 0;
};
