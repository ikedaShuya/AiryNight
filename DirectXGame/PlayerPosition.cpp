#define NOMINMAX
#include "Player.h"
#include "PlayerHpObserver.h"
#include "PlayerState.h"

#include <memory>
#include <numbers>

using namespace KamataEngine;

// ============================================================
// 位置・座標
// ============================================================

Vector3 Player::GetWorldPosition() const {

	// ワールド座標を入れる変数
	Vector3 worldPos{};

	// ワールド行列の平行移動成分を取得
	worldPos.x = worldTransform_.matWorld_.m[3][0];
	worldPos.y = worldTransform_.matWorld_.m[3][1];
	worldPos.z = worldTransform_.matWorld_.m[3][2];

	return worldPos;
}

void Player::SetPosition(const Vector3& position) {
	worldTransform_.translation_ = position;
	velocity_ = {};
	onGround_ = false;
	jumpCount_ = 0;
	jumpBufferTimer_ = 0;
	isAttacking_ = false;
	attackTimer_ = 0;
	requestDash_ = false;
	dashTimer_ = 0;
	dashCoolTime_ = 0;
	dashEndTimer_ = 0;
	isTouchingRightWall_ = false;
	isTouchingLeftWall_ = false;
	wallJumpLockTimer_ = 0;
	comboStep_ = 0;
	comboQueued_ = false;
	hitEnemies_.clear();
	attackStartedInAir_ = false;
	isChargingAttack_ = false;
	requestChargedAttack_ = false;
	isChargedAttack_ = false;
	wasJPressed_ = false;
	chargeTimer_ = 0;
}

void Player::ResetForRestart(const Vector3& position) {

	// 位置と移動速度
	SetPosition(position);
	dashAfterimageTimer_ = 0;

	// 操作要求
	requestMoveLeft_ = false;
	requestMoveRight_ = false;
	requestJump_ = false;
	requestAttack_ = false;
	requestDash_ = false;
	requestChargedAttack_ = false;

	// 向き・旋回
	lrDirection_ = LRDirection::kRight;
	turnFirstRotationY_ = 0.0f;
	turnTimer_ = 0.0f;
	worldTransform_.rotation_.y = std::numbers::pi_v<float> / 2.0f;

	// 剣
	swordWorldTransform_.translation_ = position;
	swordWorldTransform_.rotation_ = {};
	swordWorldTransform_.scale_ = swordScale_;

	// HP
	hp_ = maxHp_;
	damageCoolTime_ = 0;

	// 通常状態に戻す
	state_ = std::make_unique<PlayerNormalState>();

	// 操作禁止（開始演出が終わるまで）
	isControllable_ = false;

	// HPバーに通知
	for (PlayerHpObserver* observer : observers_) {
		if (observer != nullptr) {
			observer->OnHpChanged(hp_, maxHp_);
		}
	}

	// ワールド変換を更新
	WorldTransformUpdate(worldTransform_);
	WorldTransformUpdate(swordWorldTransform_);
}