
#define NOMINMAX
#include "ParticleManager.h"
#include "Player.h"
#include "PlayerCommand.h"

#include <cmath>

using namespace KamataEngine;

// ============================================================
// 入力処理
// ============================================================

void Player::UpdateInput() {

	// 入力取得
	Input* input = Input::GetInstance();

	// コマンド生成
	MoveLeftCommand moveLeftCommand;
	MoveRightCommand moveRightCommand;
	JumpCommand jumpCommand;
	DashCommand dashCommand;

	// キー入力に応じてコマンドを実行
	if (input->PushKey(DIK_A)) {
		moveLeftCommand.Execute(*this);
	}

	if (input->PushKey(DIK_D)) {
		moveRightCommand.Execute(*this);
	}

	if (input->TriggerKey(DIK_SPACE)) {
		jumpCommand.Execute(*this);
	}

	// Jキーの長押し・離した瞬間を判定
	bool isJPressed = input->PushKey(DIK_J);

	if (isJPressed && !wasJPressed_) {

		if (isAttacking_) {
			// 攻撃中ならコンボ入力
			requestAttack_ = true;
		} else {
			// 攻撃していなければ溜め開始
			isChargingAttack_ = true;
			chargeTimer_ = 0;
		}
	}

	// 溜め中
	if (isJPressed && isChargingAttack_) {

		if (chargeTimer_ < kChargeMaxFrame) {
			chargeTimer_++;
		}

		UpdateChargeParticles();
	}

	// Jキーを離した瞬間
	if (!isJPressed && wasJPressed_ && isChargingAttack_) {

		if (chargeTimer_ >= kChargeMinFrame) {

			requestChargedAttack_ = true;

			// 溜め攻撃の放出エフェクト
			CreateChargeReleaseParticles();

		} else {
			requestAttack_ = true;
		}

		isChargingAttack_ = false;
		chargeTimer_ = 0;
	}

	wasJPressed_ = isJPressed;

	// ダッシュ
	if (input->TriggerKey(DIK_LSHIFT)) {
		dashCommand.Execute(*this);
	}
}

// ============================================================
// 溜め攻撃エフェクト
// ============================================================

// 溜め中のパーティクル生成
void Player::UpdateChargeParticles() {

	if (!chargeParticleManager_) {
		return;
	}

	bool isMaxCharge = chargeTimer_ >= kChargeMaxFrame;

	int interval = 3;

	if (isMaxCharge) {
		interval = 2;
	}

	if (chargeTimer_ % interval != 0) {
		return;
	}

	float angle = static_cast<float>(chargeTimer_) * 0.9f;
	float radius = 1.5f;

	float offsetX = std::cos(angle) * radius;
	float offsetY = std::sin(angle) * radius;

	Vector3 position = worldTransform_.translation_;
	position.x += offsetX;
	position.y += offsetY;

	float chargeRate = static_cast<float>(chargeTimer_) / static_cast<float>(kChargeMaxFrame);

	float speed = 0.06f + chargeRate * 0.06f;

	Vector3 velocity = {-offsetX / radius * speed, -offsetY / radius * speed, 0.0f};
	Vector3 acceleration = {};

	float particleScale = 0.08f + chargeRate * 0.10f;

	if (isMaxCharge) {
		particleScale = 0.24f;
	}

	Vector3 scale = {particleScale, particleScale, particleScale};
	Vector3 rotationVelocity = {0.0f, 0.0f, 0.08f};

	chargeParticleManager_->AddParticle(position, velocity, acceleration, scale, rotationVelocity, 20);
}

// 溜め攻撃の放出パーティクル生成
void Player::CreateChargeReleaseParticles() {

	if (!chargeParticleManager_) {
		return;
	}

	bool isMaxCharge = chargeTimer_ >= kChargeMaxFrame;

	int particleCount = 12;
	float particleSpeed = 0.18f;
	float particleScale = 0.15f;

	if (isMaxCharge) {
		particleCount = 20;
		particleSpeed = 0.30f;
		particleScale = 0.24f;
	}

	const float pi = 3.14159265f;
	const float twoPi = pi * 2.0f;

	for (int i = 0; i < particleCount; i++) {

		float angle = twoPi * static_cast<float>(i) / static_cast<float>(particleCount);

		Vector3 position = worldTransform_.translation_;
		position.x += std::cos(angle) * 0.5f;
		position.y += std::sin(angle) * 0.5f;

		Vector3 velocity = {std::cos(angle) * particleSpeed, std::sin(angle) * particleSpeed, 0.0f};
		Vector3 acceleration = {};
		Vector3 scale = {particleScale, particleScale, particleScale};
		Vector3 rotationVelocity = {0.0f, 0.0f, 0.12f};

		chargeParticleManager_->AddParticle(position, velocity, acceleration, scale, rotationVelocity, 25);
	}
}