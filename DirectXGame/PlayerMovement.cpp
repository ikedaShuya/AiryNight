#define NOMINMAX
#include "Player.h"
#include "DashAfterimage.h"

#include <algorithm>
#include <cmath>

using namespace KamataEngine;

// ============================================================
// 移動・入力
// ============================================================

void Player::UpdateMovement() {

	// 壁ジャンプ後の操作制限時間
	if (wallJumpLockTimer_ > 0) {
		wallJumpLockTimer_--;
	}

	// ジャンプ入力をバッファに保存
	if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
		jumpBufferTimer_ = jumpBufferFrame_;
	}

	if (jumpBufferTimer_ > 0) {
		jumpBufferTimer_--;
	}

	// ダッシュ処理
	ProcessDash();

	InputMove();

	// 衝突判定を初期化
	CollisionMapInfo collisionMapInfo;
	collisionMapInfo.move = velocity_;

	// マップ衝突チェック
	CheckMapCollision(collisionMapInfo);

	worldTransform_.translation_ += collisionMapInfo.move;

	// ダッシュ中の姿を一定間隔で残像として記録
	if (dashTimer_ > 0 && dashAfterimage_ != nullptr) {

		if (dashAfterimageTimer_ <= 0) {
			dashAfterimage_->Add(worldTransform_);
			dashAfterimageTimer_ = 3;
		} else {
			dashAfterimageTimer_--;
		}

	} else {
		dashAfterimageTimer_ = 0;
	}

	// 天井に当たった?
	if (collisionMapInfo.ceiling) {
		velocity_.y = 0;
	}

	UpdateOnGround(collisionMapInfo);
	UpdateOnWall(collisionMapInfo);

	ProcessJump();

	// ダッシュ時間を減らす
	if (dashTimer_ > 0) {
		dashTimer_--;

		if (dashTimer_ == 0) {
			dashEndTimer_ = kDashEndFrame;
		}
	}
}

void Player::InputMove() {

	if (!onGround_) {
		ApplyGravity();
	}
	InputHorizontal();
}

void Player::InputHorizontal() {

	// 壁ジャンプ直後は横入力を一時的に無効化
	if (wallJumpLockTimer_ > 0) {
		requestMoveLeft_ = false;
		requestMoveRight_ = false;
		return;
	}

	// ダッシュ中は通常移動を停止
	if (dashTimer_ > 0) {
		requestMoveLeft_ = false;
		requestMoveRight_ = false;
		return;
	}

	// ダッシュ終了後の減速中
	if (dashEndTimer_ > 0) {
		requestMoveLeft_ = false;
		requestMoveRight_ = false;
		return;
	}

	bool pushD = requestMoveRight_;
	bool pushA = requestMoveLeft_;

	requestMoveRight_ = false;
	requestMoveLeft_ = false;

	float inputDirection = 0.0f;

	if (pushD && !pushA) {
		inputDirection = 1.0f;
	} else if (pushA && !pushD) {
		inputDirection = -1.0f;
	}

	// 向き変更
	if (inputDirection > 0.0f && lrDirection_ != LRDirection::kRight) {
		lrDirection_ = LRDirection::kRight;
		turnFirstRotationY_ = worldTransform_.rotation_.y;
		turnTimer_ = timeTurn_;
	} else if (inputDirection < 0.0f && lrDirection_ != LRDirection::kLeft) {
		lrDirection_ = LRDirection::kLeft;
		turnFirstRotationY_ = worldTransform_.rotation_.y;
		turnTimer_ = timeTurn_;
	}

	float acceleration = acceleration_;
	float attenuation = attenuation_;
	float limitSpeed = limitRunSpeed_;

	// 空中移動
	if (!onGround_) {
		acceleration = kAirAcceleration;
		attenuation = kAirAttenuation;
	}

	// 攻撃中は移動を抑える
	if (isAttacking_) {
		acceleration *= 0.65f;
		attenuation = onGround_ ? 0.38f : 0.15f;
		limitSpeed = 0.12f;
	}

	if (inputDirection != 0.0f) {

		// 反対方向への入力なら強めにブレーキ
		if (velocity_.x * inputDirection < 0.0f) {
			velocity_.x += inputDirection * acceleration * 2.5f;
		} else {
			velocity_.x += inputDirection * acceleration;
		}

	} else {

		// 入力がない場合は減速
		velocity_.x *= (1.0f - attenuation);

		if (std::abs(velocity_.x) < 0.001f) {
			velocity_.x = 0.0f;
		}
	}

	velocity_.x = std::clamp(velocity_.x, -limitSpeed, limitSpeed);
}

// ============================================================
// ジャンプ・ダッシュ・重力
// ============================================================

void Player::ProcessJump() {

	if (!requestJump_) {
		return;
	}

	requestJump_ = false;

	if (jumpBufferTimer_ <= 0) {
		return;
	}

	// 壁ジャンプ
	if (!onGround_ && (isTouchingRightWall_ || isTouchingLeftWall_)) {

		// 壁と反対方向へ飛ぶ
		if (isTouchingRightWall_) {
			velocity_.x = -kWallJumpSpeed;
			lrDirection_ = LRDirection::kLeft;
		} else {
			velocity_.x = kWallJumpSpeed;
			lrDirection_ = LRDirection::kRight;
		}

		velocity_.y = kWallJumpPower;
		wallJumpLockTimer_ = kWallJumpLockFrame;
		jumpCount_ = 1;
		jumpBufferTimer_ = 0;

		turnFirstRotationY_ = worldTransform_.rotation_.y;
		turnTimer_ = timeTurn_;
		return;
	}

	if (jumpCount_ >= maxJumpCount_) {
		return;
	}

	if (jumpCount_ == 0) {
		velocity_.y = jumpAcceleration_;
	} else {
		velocity_.y = jumpAcceleration_ * secondJumpPowerRate_;
	}

	onGround_ = false;
	jumpCount_++;
	jumpBufferTimer_ = 0;
}

void Player::ProcessDash() {

	if (dashCoolTime_ > 0) {
		dashCoolTime_--;
	}

	if (requestDash_) {
		requestDash_ = false;

		if (dashTimer_ <= 0 && dashCoolTime_ <= 0) {
			dashTimer_ = kDashFrame;
			dashCoolTime_ = kDashCoolTime;
			dashEndTimer_ = 0;
		}
	}

	if (dashTimer_ > 0) {

		if (lrDirection_ == LRDirection::kRight) {
			velocity_.x = kDashSpeed;
		} else {
			velocity_.x = -kDashSpeed;
		}

		return;
	}

	if (dashEndTimer_ > 0) {

		float rate = static_cast<float>(dashEndTimer_) / kDashEndFrame;

		if (lrDirection_ == LRDirection::kRight) {
			velocity_.x = kDashSpeed * rate;
		} else {
			velocity_.x = -kDashSpeed * rate;
		}

		dashEndTimer_--;
	}
}

void Player::ApplyGravity() {

	// 空中のみ重力
	if (onGround_) {
		return;
	}

	// 落下速度
	velocity_ += Vector3(0, -gravityAcceleration_, 0);

	// 2段ジャンプ中は落下を少し抑える
	if (velocity_.y < 0.0f && jumpCount_ == 2) {
		velocity_.y *= secondJumpFallRate_;
	}

	// 落下速度制限
	velocity_.y = std::max(velocity_.y, -limitFallSpeed_);
}