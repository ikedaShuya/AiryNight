#include "EnemyManager.h"
#include "EnemyMovementStrategy.h"
#include "MapChipField.h"
#include "SpeedBoostMovementDecorator.h"
#include "StagePlacementData.h"

using namespace KamataEngine;

namespace {

// 敵の移動方法を設定する関数
using EnemyMovementSetupFunction = void (*)(Enemy&);

// 高速追跡
void SetupSpeedBoostChase(Enemy& enemy) { enemy.SetMovementStrategy(std::make_unique<SpeedBoostMovementDecorator>(std::make_unique<ChaseMovementStrategy>())); }

// 通常巡回
void SetupPatrol(Enemy& enemy) { enemy.SetMovementStrategy(std::make_unique<PatrolMovementStrategy>()); }

// 敵の移動方法テーブル
constexpr EnemyMovementSetupFunction kEnemyMovementSetups[] = {
    SetupSpeedBoostChase,
    SetupPatrol,
};

constexpr int kEnemyMovementSetupCount = static_cast<int>(sizeof(kEnemyMovementSetups) / sizeof(kEnemyMovementSetups[0]));

} // namespace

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
		int enemyX = static_cast<int>(position.x);

		if (gateEnemyX == -1 || enemyX > gateEnemyX) {
			gateEnemyX = enemyX;
		}
	}

	// 配置データから敵を生成
	int enemyIndex = 0;

	for (const auto& position : enemyPositions) {

		Vector3 enemyPosition = mapChipField->GetMapChipPositionByIndex(position.x, position.y);

		auto enemy = std::make_unique<Enemy>();

		enemy->Initialize(model_, camera_, enemyPosition);
		enemy->SetMapChipField(mapChipField);

		// テーブルから移動方法を設定
		int movementIndex = enemyIndex % kEnemyMovementSetupCount;
		kEnemyMovementSetups[movementIndex](*enemy);

		// 門番を設定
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