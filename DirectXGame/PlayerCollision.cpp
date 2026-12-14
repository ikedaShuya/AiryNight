#include "Player.h"
#include <cmath>

using namespace KamataEngine;

// ============================================================
// プレイヤー・敵・剣の当たり判定
// ============================================================

AABB Player::GetAABB() const {

	Vector3 worldPos = GetWorldPosition();

	AABB aabb{};

	aabb.min = {worldPos.x - width_ / 2.0f, worldPos.y - height_ / 2.0f, worldPos.z - width_ / 2.0f};
	aabb.max = {worldPos.x + width_ / 2.0f, worldPos.y + height_ / 2.0f, worldPos.z + width_ / 2.0f};

	return aabb;
}

void Player::OnCollision(const Enemy* enemy) {
	(void)enemy;

	// 敵との接触ダメージ
	TakeDamage(contactDamage_);
}

AABB Player::GetSwordAABB() const {

	Vector3 pos = swordWorldTransform_.translation_;
	Vector3 scale = swordWorldTransform_.scale_;

	float dir = (lrDirection_ == LRDirection::kRight) ? 1.0f : -1.0f;
	float swordWidth = swordHitboxWidth_ * scale.y;
	float swordHeight = swordHitboxHeight_ * scale.z;
	float swordDepth = swordHitboxDepth_ * scale.z;

	float angleZ = swordWorldTransform_.rotation_.z;
	Vector3 forward = Vector3(dir * std::cos(angleZ), 0.0f, 0.0f);

	// 剣の中心を少し手前にずらす（剣先すぎると当たらないので）
	Vector3 center = pos + forward * (swordHitboxLength_ * swordHitboxCenterRate_);

	AABB aabb{};
	aabb.min = {center.x - swordWidth / 2.0f, center.y - swordHeight / 2.0f, center.z - swordDepth / 2.0f};
	aabb.max = {center.x + swordWidth / 2.0f, center.y + swordHeight / 2.0f, center.z + swordDepth / 2.0f};

	return aabb;
}