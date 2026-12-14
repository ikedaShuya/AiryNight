#define NOMINMAX
#include "Player.h"

#include <algorithm>
#include <numbers>

using namespace KamataEngine;

// ============================================================
// ワールド変換
// ============================================================

void Player::UpdateTransform() {

	// 剣の位置
	swordWorldTransform_.translation_ = worldTransform_.translation_ + Vector3((lrDirection_ == LRDirection::kRight ? 1 : -1) * swordOffsetX_, 0.0f, 0.0f);

	// 旋回制御
	if (turnTimer_ > 0.0f) {

		turnTimer_ = std::max(turnTimer_ - (1.0f / 60.0f), 0.0f);

		static constexpr float destinationRotationYTable[] = {std::numbers::pi_v<float> / 2.0f, std::numbers::pi_v<float> * 3.0f / 2.0f};

		float destinationRotationY = destinationRotationYTable[static_cast<uint32_t>(lrDirection_)];

		worldTransform_.rotation_.y = EaseInOut(destinationRotationY, turnFirstRotationY_, turnTimer_ / timeTurn_);
	}

	// ワールド変換を更新
	WorldTransformUpdate(worldTransform_);
	WorldTransformUpdate(swordWorldTransform_);
}