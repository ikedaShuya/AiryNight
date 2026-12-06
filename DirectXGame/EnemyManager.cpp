#include "EnemyManager.h"
#include "EnemyMovementStrategy.h"
#include "SpeedBoostMovementDecorator.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace KamataEngine;

void EnemyManager::Initialize(Model* model, Camera* camera) {
	model_ = model;
	camera_ = camera;
}

void EnemyManager::Generate(const StagePlacementData& placementData, MapChipField* mapChipField) {

	gateEnemy_ = nullptr;
	gateEnemyDefeated_ = false;

	// 最もゴールに近い敵を門番にする
	int gateEnemyX = -1;

	for (const auto& position : placementData.GetEnemyPositions()) {
		if (static_cast<int>(position.x) > gateEnemyX) {
			gateEnemyX = static_cast<int>(position.x);
		}
	}

	// 既存の敵を削除
	enemies_.clear();

	// 配置データから敵を生成
	int enemyIndex = 0;

	for (const StagePlacementData::EnemyPosition& position : placementData.GetEnemyPositions()) {

		Vector3 enemyPosition = mapChipField->GetMapChipPositionByIndex(position.x, position.y);

		std::unique_ptr<Enemy> enemy = std::make_unique<Enemy>();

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
	for (const std::unique_ptr<Enemy>& enemy : enemies_) {
		enemy->Update(player);
	}
}

void EnemyManager::Draw() {
	for (const std::unique_ptr<Enemy>& enemy : enemies_) {
		enemy->Draw();
	}
}

int EnemyManager::RemoveDeadEnemies() {

	int removedCount = 0;

	for (auto it = enemies_.begin(); it != enemies_.end();) {

		if ((*it)->IsDead()) {

			// 門番が倒されたか確認
			if (it->get() == gateEnemy_) {
				gateEnemyDefeated_ = true;
				gateEnemy_ = nullptr;
			}

			it = enemies_.erase(it);
			removedCount++;
		} else {
			++it;
		}
	}

	return removedCount;
}

EnemyManager::~EnemyManager() { enemies_.clear(); }

void EnemyManager::DrawDebugGui() {
#ifdef USE_IMGUI

	EnemyParameters& p = Enemy::GetParameters();

	ImGui::Text("Enemy Parameters");

	ImGui::SameLine();

	// 全パラメータを初期値に戻す
	if (ImGui::Button("Reset All")) {
		p = EnemyParameters{};

		// 現在出現している敵のHPも初期値に戻す
		for (const auto& enemy : enemies_) {
			enemy->SetMaxHp(p.maxHp);
		}
	}

	// 移動
	if (ImGui::CollapsingHeader("Movement", ImGuiTreeNodeFlags_DefaultOpen)) {

		ImGui::SliderFloat("Walk Speed", &p.walkSpeed, 0.001f, 0.1f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##WalkSpeed")) {
			p.walkSpeed = 0.02f;
		}

		ImGui::SliderFloat("Move Duration", &p.moveDuration, 0.1f, 10.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##MoveDuration")) {
			p.moveDuration = 2.0f;
		}

		ImGui::SliderFloat("Wait Duration", &p.waitDuration, 0.1f, 10.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##WaitDuration")) {
			p.waitDuration = 1.0f;
		}
	}

	// サイズ・衝突
	if (ImGui::CollapsingHeader("Size / Collision", ImGuiTreeNodeFlags_DefaultOpen)) {

		ImGui::SliderFloat("Width", &p.width, 0.1f, 2.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##Width")) {
			p.width = 0.8f;
		}

		ImGui::SliderFloat("Height", &p.height, 0.1f, 2.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##Height")) {
			p.height = 0.8f;
		}

		ImGui::SliderFloat("Blank", &p.blank, 0.0f, 0.2f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##Blank")) {
			p.blank = 0.04f;
		}

		ImGui::SliderFloat("Floor Ahead Distance", &p.floorAheadDistance, 0.0f, 1.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##FloorAheadDistance")) {
			p.floorAheadDistance = 0.15f;
		}
	}

	// 落下
	if (ImGui::CollapsingHeader("Falling", ImGuiTreeNodeFlags_DefaultOpen)) {

		ImGui::SliderFloat("Gravity", &p.gravity, 0.001f, 0.1f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##Gravity")) {
			p.gravity = 0.02f;
		}

		ImGui::SliderFloat("Max Fall Speed", &p.maxFallSpeed, 0.01f, 2.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##MaxFallSpeed")) {
			p.maxFallSpeed = 0.42f;
		}

		ImGui::SliderFloat("Fall Death Y", &p.fallDeathY, -30.0f, 0.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##FallDeathY")) {
			p.fallDeathY = -10.0f;
		}
	}

	// HP・無敵時間
	if (ImGui::CollapsingHeader("HP / Damage", ImGuiTreeNodeFlags_DefaultOpen)) {

		if (ImGui::SliderInt("Max HP", &p.maxHp, 1, 20)) {
			for (const auto& enemy : enemies_) {
				enemy->SetMaxHp(p.maxHp);
			}
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset##MaxHP")) {
			p.maxHp = 3;
			for (const auto& enemy : enemies_) {
				enemy->SetMaxHp(p.maxHp);
			}
		}

		ImGui::SliderInt("Invincible Frame", &p.invincibleFrame, 0, 120);
		ImGui::SameLine();
		if (ImGui::Button("Reset##InvincibleFrame")) {
			p.invincibleFrame = 20;
		}
	}

	// ノックバック
	if (ImGui::CollapsingHeader("Knockback", ImGuiTreeNodeFlags_DefaultOpen)) {

		ImGui::SliderFloat("Knockback Attenuation", &p.knockbackAttenuation, 0.0f, 1.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##KnockbackAttenuation")) {
			p.knockbackAttenuation = 0.85f;
		}

		ImGui::SliderFloat("Knockback Power", &p.knockbackPower, 0.0f, 1.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##KnockbackPower")) {
			p.knockbackPower = 0.25f;
		}

		ImGui::SliderFloat("Knockback Turn Threshold", &p.knockbackTurnThreshold, 0.0f, 0.1f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##KnockbackTurnThreshold")) {
			p.knockbackTurnThreshold = 0.01f;
		}
	}

	// アニメーション
	if (ImGui::CollapsingHeader("Animation", ImGuiTreeNodeFlags_DefaultOpen)) {

		ImGui::SliderFloat("Base Angle", &p.baseAngle, -3.14f, 3.14f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##BaseAngle")) {
			p.baseAngle = -1.5f;
		}

		ImGui::SliderFloat("Neck Roll Angle", &p.neckRollAngle, 0.0f, 3.14f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##NeckRollAngle")) {
			p.neckRollAngle = 1.0f;
		}

		ImGui::SliderFloat("Neck Roll Speed", &p.neckRollSpeed, 0.0f, 10.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##NeckRollSpeed")) {
			p.neckRollSpeed = 4.0f;
		}

		ImGui::SliderFloat("Neck Nod Angle", &p.neckNodAngle, 0.0f, 1.5f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##NeckNodAngle")) {
			p.neckNodAngle = 0.3f;
		}

		ImGui::SliderFloat("Neck Nod Speed", &p.neckNodSpeed, 0.0f, 10.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##NeckNodSpeed")) {
			p.neckNodSpeed = 2.0f;
		}

		ImGui::SliderFloat("Body Sway Amount", &p.bodySwayAmount, 0.0f, 0.1f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##BodySwayAmount")) {
			p.bodySwayAmount = 0.01f;
		}

		ImGui::SliderFloat("Body Sway Speed", &p.bodySwaySpeed, 0.0f, 5.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##BodySwaySpeed")) {
			p.bodySwaySpeed = 0.8f;
		}

		ImGui::SliderFloat("Return Speed", &p.returnSpeed, 0.001f, 1.0f);
		ImGui::SameLine();
		if (ImGui::Button("Reset##ReturnSpeed")) {
			p.returnSpeed = 0.12f;
		}
	}

#endif
}