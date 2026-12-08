#pragma once
#include "KamataEngine.h"

// エフェクトの基底クラス
class BaseEffect 
{
public:
	// 仮想デストラクタ
	virtual ~BaseEffect() = default;

	// 仮想関数
	// 発生位置を渡して演出を開始する。モデルなどの追加情報は派生クラスで扱う。
	virtual void Initialize(const KamataEngine::Vector3& position) = 0;
	// 各演出の時間・姿勢・色を進める。
	virtual void Update() = 0;
	// 演出固有の描画を行う。
	virtual void Draw() = 0;
	// 所有側が演出を削除してよいかを返す。
	virtual bool IsDead() const = 0;
};