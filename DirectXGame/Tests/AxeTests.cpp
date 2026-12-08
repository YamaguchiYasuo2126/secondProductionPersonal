#include "../Axe.h"
#include "../AxeShockwaveState.h"
#include "../Bow.h"
#include "../Health.h"
#include "../MeleeCollision.h"
#include "../TopDownMap.h"
#include <cassert>
#include <cmath>
#include <limits>

namespace {
void Tap(Axe& axe) { axe.Update(0.03f, true, true); axe.Update(0.01f, false, false); }
bool Near(float a, float b) { return std::abs(a - b) < 0.001f; }
}

int main()
{
	Axe axe;
	axe.Reset();
	axe.Update(0.25f, true, true); // 0.2秒を超える短押しも通常攻撃として受け付ける。
	assert(axe.IsCharging() && !axe.IsAttacking());
	axe.Update(0.01f, false, false);
	assert(axe.JustStarted() && !axe.IsChargedAttack() && !axe.IsHitWindow());
	axe.Update(0.13f, false, false);
	assert(axe.IsHitWindow() && !axe.ConsumeShockwave());
	Health health;
	health.Reset(50.0f);
	assert(axe.RegisterHit(1) && !axe.RegisterHit(1) && axe.RegisterHit(2));
	health.ApplyDamage(axe.GetAttack().damage);
	assert(health.Current() == 15.0f);
	axe.Update(0.04f, false, false);
	assert(axe.IsHitWindow() && !axe.RegisterHit(1));
	axe.Update(0.1f, true, true);
	assert(axe.IsHitWindow() && !axe.JustStarted());
	axe.Update(1.0f, true, true);
	axe.Update(0.01f, false, false);
	assert(!axe.IsAttacking() && !axe.JustStarted()); // 硬直中の保持・連打は予約しない。
	Tap(axe);
	axe.Update(0.13f, false, false);
	assert(axe.RegisterHit(1));
	health.ApplyDamage(axe.GetAttack().damage);
	assert(health.IsEmpty());

	// 半分のチャージを離すと振り下ろし、着地の瞬間に1回だけ衝撃波が出る。
	axe.Reset();
	axe.Update((Axe::kChargeStart + Axe::kFullCharge) * 0.5f, true, true);
	assert(Near(axe.GetChargeRatio(), 0.5f) && !axe.ConsumeShockwave());
	axe.Update(0.01f, false, false);
	assert(axe.IsChargedAttack() && Near(axe.GetAttack().damage, 67.5f));
	auto changed = axe.GetSettings();
	changed.chargeMaxDamage = 900.0f;
	changed.chargeMaxRadius = 10.0f;
	axe.SetSettings(changed); // 離した後の編集で発動済みの性能を書き換えない。
	axe.Update(0.1f, false, false);
	assert(!axe.ConsumeShockwave() && !axe.IsHitWindow());
	axe.Update(0.15f, false, false);
	const auto half = axe.ConsumeShockwave();
	assert(half && Near(half->damage, 67.5f) && Near(half->radius, 3.0f));
	assert(!axe.ConsumeShockwave() && !axe.IsHitWindow()); // 扇の攻撃を重ねて二重に当てない。
	axe.Update(0.1f, false, false);
	assert(!axe.ConsumeShockwave());

	axe.SetSettings(Axe::Settings{});
	axe.Reset();
	axe.Update(0.5f, true, true);
	axe.Update(0.5f, false, true);
	axe.Update(1.0f, false, true);
	assert(axe.GetChargeRatio() == 1.0f && !axe.IsAttacking()); // 最大でも離すまで発動しない。
	axe.Update(0.01f, false, false);
	axe.Update(1.0f, false, false); // 着地を飛び越す長いフレームでも通知は1回。
	const auto full = axe.ConsumeShockwave();
	assert(full && full->damage == 90.0f && full->radius == 4.0f);
	axe.Update(0.01f, false, false);
	assert(!axe.ConsumeShockwave());

	// 回避・メニュー・切断によるキャンセルは、通常攻撃や衝撃波を後から発生させない。
	axe.Reset();
	axe.Update(0.8f, true, true);
	axe.Cancel();
	axe.Update(0.01f, false, false);
	assert(!axe.IsAttacking() && !axe.ConsumeShockwave());
	axe.Update(0.8f, true, true);
	axe.Update(0.01f, false, false);
	axe.Update(0.1f, false, false);
	axe.Cancel();
	const float cancelled = axe.GetElapsed();
	axe.Update(0.01f, true, true);
	assert(axe.GetElapsed() > cancelled && !axe.JustStarted() && !axe.ConsumeShockwave());
	axe.Update(1.0f, false, false, false);
	assert(!axe.ConsumeShockwave());
	axe.SetSettings({-1.0f, std::numeric_limits<float>::quiet_NaN()});
	assert(axe.GetSettings().damage == 0.0f && axe.GetSettings().range == 1.25f);

	// 円は時間で広がり、同じ敵への命中は1回だけ。広がり終わった後は見た目だけ残す。
	AxeShockwaveState wave(*full);
	wave.Update(0.1f);
	assert(wave.Reaches(1.0f, 0.0f, 0.55f) && !wave.Reaches(3.0f, 0.0f, 0.55f));
	assert(wave.RegisterHit(1) && !wave.RegisterHit(1) && wave.RegisterHit(2));
	wave.Update(0.2f);
	assert(Near(wave.Radius(), 4.0f) && wave.Reaches(4.54f, 0.0f, 0.55f));
	assert(!wave.Reaches(4.56f, 0.0f, 0.55f));
	wave.Update(0.02f);
	assert(!wave.Reaches(0.0f, 0.0f, 0.55f) && !wave.IsDead());
	wave.Update(0.2f);
	assert(wave.IsDead());
	AxeShockwaveState skipped(*full);
	skipped.Update(1.0f);
	assert(skipped.Reaches(3.0f, 0.0f, 0.55f));
	skipped.Update(0.0f);
	assert(!skipped.Reaches(3.0f, 0.0f, 0.55f));
	// 正面・背面・射程端・扇の端・対角線方向で円と扇の接触を確認する。
	constexpr float angle = Axe::kHalfAngleDegrees * 3.14159265f / 180.0f;
	const auto hits = [angle](float x, float z) {
		return MeleeCollision::SectorHitsCircle(x, z, 0.0f, 1.0f, 2.5f, angle, 0.55f);
	};
	assert(hits(0.0f, 2.0f) && hits(0.0f, 3.04f));
	assert(!hits(0.0f, 3.06f) && !hits(0.0f, -1.0f));
	assert(hits(0.0f, 0.0f));
	assert(hits(2.0f, 1.2f) && !hits(2.0f, 0.5f));
	constexpr float diagonal = 0.70710678f;
	assert(MeleeCollision::SectorHitsCircle(1.5f, 1.5f, diagonal, diagonal, 2.5f, angle, 0.55f));
	assert(!MeleeCollision::SectorHitsCircle(-1.5f, -1.5f, diagonal, diagonal, 2.5f, angle, 0.55f));

	// 範囲内に見える敵でも、中心までの線分が壁や穴を通れば命中させない。
	TopDownMap map;
	map.Load("Tests/fixtures/topdown_room_small.tmj");
	assert(MeleeCollision::SectorHitsCircle(8.0f, 0.0f, 1.0f, 0.0f, 10.0f, angle, 0.55f));
	assert(map.SegmentHitsSolid(-8.0f, 0.0f, 0.0f, 0.0f));
	assert(map.SegmentHitsSolid(0.0f, 0.0f, 8.0f, 0.0f));
	assert(!map.SegmentHitsSolid(0.0f, 4.0f, 2.0f, 4.0f));

	// 斧装備中も弓の発射待ち時間を維持し、勝手に発射しない。
	Bow bow;
	bow.Reset();
	bow.Update(0.01f, true, true);
	bow.Update(0.01f, false, false);
	assert(bow.ConsumeShot());
	bow.Update(0.0f, false, false, false);
	
	bow.Update(0.01f, true, true);
	bow.Update(0.0f, false, false);
	assert(!bow.ConsumeShot()); // 装備変更でも発射待ち時間は消さない。
	bow.Update(Bow::kShotInterval + 0.01f, false, false, false);
	assert(!bow.ConsumeShot());
}
