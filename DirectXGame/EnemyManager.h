#pragma once
#include "Enemy.h"
#include "KamataEngine.h"
#include "MapChipField.h"
#include "StagePlacementData.h"
#include <list>
#include <memory>

class EnemyManager {
public:
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera);
	void Generate(const StagePlacementData& placementData, MapChipField* mapChipField);
	void Update(Player* player);
	void Draw();
	int RemoveDeadEnemies();
	const std::list<std::unique_ptr<Enemy>>& GetEnemies() const { return enemies_; }
	~EnemyManager();

	// 敵のパラメータ調整画面
	void DrawDebugGui();

	// 門番を倒したか
	bool IsGateEnemyDefeated() const { return gateEnemyDefeated_; }

private:
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	std::list<std::unique_ptr<Enemy>> enemies_;

	// 門番
	Enemy* gateEnemy_ = nullptr;
	bool gateEnemyDefeated_ = false;
};