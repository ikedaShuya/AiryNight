#define NOMINMAX
#include "Player.h"
#include "PlayerHpObserver.h"
#include <algorithm>
#include <cmath>

using namespace KamataEngine;

// ============================================================
// 攻撃・コンボ
// ============================================================

void Player::ProcessAttack() {

	// 溜め攻撃開始
	if (!isAttacking_ && requestChargedAttack_) {

		requestChargedAttack_ = false;
		requestAttack_ = false;

		isAttacking_ = true;
		isChargedAttack_ = true;

		comboStep_ = 0;
		comboQueued_ = false;
		attackTimer_ = kChargedAttackFrame;

		attackStartedInAir_ = !onGround_;

		hitEnemies_.clear();

		swordStartRotation_ = swordWorldTransform_.rotation_;
		swordStartTranslation_ = swordWorldTransform_.translation_;
	}

	// 通常攻撃開始
	if (!isAttacking_ && requestAttack_) {

		requestAttack_ = false;

		isAttacking_ = true;
		isChargedAttack_ = false;

		comboStep_ = 1;
		comboQueued_ = false;
		attackTimer_ = attackFrame_;

		attackStartedInAir_ = !onGround_;

		hitEnemies_.clear();

		attackStartedInAir_ = !onGround_;

		hitEnemies_.clear();

		swordStartRotation_ = swordWorldTransform_.rotation_;
		swordStartTranslation_ = swordWorldTransform_.translation_;
	}

	if (!isAttacking_) {
		return;
	}

	// 溜め攻撃中はコンボ入力を受け付けない
	if (isChargedAttack_) {
		requestAttack_ = false;
	} else if (requestAttack_) {

		if (attackTimer_ <= kComboInputWindow && comboStep_ < kMaxComboStep) {
			comboQueued_ = true;
		}

		requestAttack_ = false;
	}

	attackTimer_--;

	float attackFrame = static_cast<float>(isChargedAttack_ ? kChargedAttackFrame : attackFrame_);
	float t = 1.0f - static_cast<float>(attackTimer_) / attackFrame;
	float dir = (lrDirection_ == LRDirection::kRight) ? 1.0f : -1.0f;

	float startAngle = 0.0f;
	float endAngle = 0.0f;

	if (isChargedAttack_) {

		// 溜め攻撃：大きく振り下ろす
		startAngle = -1.8f * dir;
		endAngle = 1.8f * dir;

	} else if (attackStartedInAir_) {

		// 空中攻撃：斬り下ろし
		startAngle = -0.8f * dir;
		endAngle = 1.3f * dir;

	} else {

		// 地上攻撃：3段コンボ
		if (comboStep_ == 1) {
			startAngle = 0.0f;
			endAngle = -1.2f * dir;
		} else if (comboStep_ == 2) {
			startAngle = 1.2f * dir;
			endAngle = -1.5f * dir;
		} else if (comboStep_ == 3) {
			startAngle = -1.5f * dir;
			endAngle = 1.5f * dir;
		}
	}

	// 剣の振り
	if (t < 0.5f) {
		float rate = t / 0.5f;
		swordWorldTransform_.rotation_.z = EaseOut(startAngle, endAngle, rate);
	} else {
		float rate = (t - 0.5f) / 0.5f;
		swordWorldTransform_.rotation_.z = EaseIn(endAngle, 0.0f, rate);
	}

	// 攻撃終了
	if (attackTimer_ <= 0) {

		// 通常攻撃の次のコンボへ
		if (!isChargedAttack_ && comboQueued_ && comboStep_ < kMaxComboStep) {

			comboStep_++;
			attackTimer_ = attackFrame_;

			comboQueued_ = false;
			hitEnemies_.clear();

			swordWorldTransform_.rotation_.z = 0.0f;

		} else {

			isAttacking_ = false;
			isChargedAttack_ = false;
			comboStep_ = 0;
			comboQueued_ = false;
			attackStartedInAir_ = false;

			hitEnemies_.clear();

			swordWorldTransform_.rotation_.z = 0.0f;
		}
	}
}

bool Player::HasHitEnemy(const Enemy* enemy) const {
	for (Enemy* hitEnemy : hitEnemies_) {
		if (hitEnemy == enemy) {
			return true;
		}
	}

	return false;
}

void Player::RegisterHitEnemy(Enemy* enemy) {
	if (enemy == nullptr) {
		return;
	}

	hitEnemies_.push_back(enemy);
}

// ============================================================
// ダメージ
// ============================================================

void Player::TakeDamage(int damage) {
	if (damageCoolTime_ > 0) {
		return;
	}

	hp_ -= damage;
	hp_ = std::max(hp_, 0);
	damageCoolTime_ = damageCoolTimeFrame_;

	// HP変更をオブザーバーに通知
	for (PlayerHpObserver* observer : observers_) {
		if (observer == nullptr) {
			continue;
		}

		observer->OnHpChanged(hp_, maxHp_);
	}
}