#include "../PhaseController.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

int main()
{
	using State = PhaseController::State;
	PhaseController phases;
	phases.Reset();
	assert(phases.GetState() == State::Preparing);
	assert(phases.GetRemainingSpawnCount() == 3);
	phases.Update(0.4f, 0);
	assert(!phases.GetSpawnRequest());
	phases.Update(0.4f, 0);
	assert(phases.GetSpawnRequest());
	// 安全な位置が見つからなくても、依頼と未出現数を保持する。
	for (int frame = 0; frame < 30; ++frame) { phases.Update(0.1f, 0); }
	assert(phases.GetState() == State::Battle && phases.GetRemainingSpawnCount() == 3);
	assert(phases.GetSpawnRequest()->spawnIndex == 0);
	phases.NotifySpawned();
	phases.Update(0.1f, 0); // 1体目を即撃破しても、出現間隔中に次へ進まない。
	assert(phases.GetState() == State::Battle && !phases.GetSpawnRequest());
	assert(phases.GetRemainingSpawnCount() == 2);

	// 生存上限に達している間は、出現間隔が終わっても新たな依頼を出さない。
	phases.Reset({{3, 0.1f, 1, 1.0f, PhaseController::SpawnPattern::Front}});
	phases.Update(1.0f, 0);
	phases.NotifySpawned();
	phases.Update(1.0f, 1);
	assert(!phases.GetSpawnRequest());
	phases.Update(0.0f, 0);
	assert(phases.GetSpawnRequest()->spawnIndex == 1);
	phases.NotifySpawned();
	phases.NotifySpawned(); // 二重通知で数が増えない。
	assert(phases.GetRemainingSpawnCount() == 1);

	// ボスのあとに試遊用の混成戦。各全滅後は報酬の確定を待ち、確定前には進まない。
	phases.Reset();
	std::size_t alive = 0, totalSpawned = 0, lastPhase = 0;
	int transitions = 0, rewards = 0, ranged = 0;
	for (int frame = 0; frame < 300 && phases.GetState() != State::Complete; ++frame)
	{
		// たまに生存数を0にする。出現待ち中にも0になるケースを含む。
		if (frame % 4 == 0) { alive = 0; }
		phases.Update(0.1f, alive);
		if (phases.GetPhaseIndex() != lastPhase)
		{
			assert(alive == 0);
			assert(phases.GetPhaseIndex() == lastPhase + 1);
			lastPhase = phases.GetPhaseIndex();
			++transitions;
		}
		if (const auto request = phases.GetSpawnRequest())
		{
			assert(request->phaseIndex == phases.GetPhaseIndex());
			assert(request->spawnIndex < (request->phaseIndex == 2 ? 1 : request->phaseIndex == 3 ? 12 : request->phaseIndex == 1 ? 6 : 3));
			assert((request->kind == PhaseController::EnemyKind::Boss) == (request->phaseIndex == 2));
			if (request->kind == PhaseController::EnemyKind::Ranged)
			{
				assert((request->phaseIndex == 1 || request->phaseIndex == 3) && request->spawnIndex % 3 == 2);
				++ranged;
			}
			phases.NotifySpawned();
			++alive;
			++totalSpawned;
		}
		if (phases.IsRewardReady())
		{
			const auto previous = phases.GetPhaseIndex();
			phases.Update(10.0f, 0); // 選ばずに待っても次へ進まない。
			assert(phases.GetPhaseIndex() == previous && !phases.GetSpawnRequest());
			assert(phases.CompleteReward());
			assert(!phases.CompleteReward());
			++rewards;
		}
	}
	assert(phases.GetState() == State::Complete && totalSpawned == 22 && transitions == 3 && rewards == 3 && ranged == 6);
	assert(phases.GetRemainingSpawnCount() == 0);
	phases.Update(10.0f, 0);
	assert(!phases.GetSpawnRequest()); // 終了後に勝手にループしない。
	phases.Reset();
	assert(phases.GetPhaseIndex() == 0 && phases.GetRemainingSpawnCount() == 3);
	phases.Update(-10.0f, 0);
	assert(phases.GetWaitRemaining() == 0.8f);
	phases.Reset({});
	assert(phases.GetState() == State::Complete && phases.GetRemainingSpawnCount() == 0);
	bool rejected = false;
	try { phases.Reset({{0, 0.1f, 1, 1.0f, PhaseController::SpawnPattern::Front}}); }
	catch (const std::invalid_argument&) { rejected = true; }
	assert(rejected);
	std::cout << "PASS: four phases, fifteen walkers, six ranged and one boss, three rewards, automatic clear, pending spawn, cap, reset\n";
}
