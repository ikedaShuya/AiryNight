#include "EnemyManager.h"
#include "EnemyMovementStrategy.h"
#include "MapChipField.h"
#include "SpeedBoostMovementDecorator.h"
#include "StagePlacementData.h"

using namespace KamataEngine;

void EnemyManager::Initialize(Model* model, Camera* camera) {
	model_ = model;
	camera_ = camera;

	gateEnemy_ = nullptr;
	gateEnemyDefeated_ = false;
}

void EnemyManager::Generate(const StagePlacementData& placementData, MapChipField* mapChipField) {

	gateEnemy_ = nullptr;
	gateEnemyDefeated_ = false;

	// 既存の敵を削除
	enemies_.clear();

	const auto& enemyPositions = placementData.GetEnemyPositions();

	// 最もゴールに近い敵のX座標を取得
	int gateEnemyX = -1;

	for (const auto& position : enemyPositions) {
		if (position.x > static_cast<uint32_t>(gateEnemyX)) {
			gateEnemyX = static_cast<int>(position.x);
		}
	}

	// 配置データから敵を生成
	int enemyIndex = 0;

	for (const auto& position : enemyPositions) {

		Vector3 enemyPosition = mapChipField->GetMapChipPositionByIndex(position.x, position.y);

		auto enemy = std::make_unique<Enemy>();

		enemy->Initialize(model_, camera_, enemyPosition);
		enemy->SetMapChipField(mapChipField);

		// 敵ごとに移動方法を設定
		if (enemyIndex % 2 == 0) {
			// 偶数番目：高速追跡
			enemy->SetMovementStrategy(std::make_unique<SpeedBoostMovementDecorator>(std::make_unique<ChaseMovementStrategy>()));
		} else {
			// 奇数番目：通常巡回
			enemy->SetMovementStrategy(std::make_unique<PatrolMovementStrategy>());
		}

		if (static_cast<int>(position.x) == gateEnemyX) {
			gateEnemy_ = enemy.get();
		}

		enemies_.push_back(std::move(enemy));

		enemyIndex++;
	}
}

void EnemyManager::Update(Player* player) {
	for (const auto& enemy : enemies_) {
		enemy->Update(player);
	}
}

void EnemyManager::Draw() {
	for (const auto& enemy : enemies_) {
		enemy->Draw();
	}
}

int EnemyManager::RemoveDeadEnemies() {

	int removedCount = 0;

	for (auto it = enemies_.begin(); it != enemies_.end();) {

		Enemy* enemy = it->get();

		if (!enemy->IsDead()) {
			++it;
			continue;
		}

		// 門番が倒されたか確認
		if (enemy == gateEnemy_) {
			gateEnemyDefeated_ = true;
			gateEnemy_ = nullptr;
		}

		it = enemies_.erase(it);
		removedCount++;
	}

	return removedCount;
}