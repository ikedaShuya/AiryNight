#include "Enemy.h"
#include "MapChipField.h"
#include "Player.h"
#include <cassert>
#include <numbers>

using namespace KamataEngine;

void Enemy::Initialize(Model* model, Camera* camera, const Vector3& position) {

	assert(model);
	assert(camera);

	model_ = model;
	camera_ = camera;

	// ワールド変換
	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.rotation_.y = std::numbers::pi_v<float> * 3.0f / 2.0f;

	// 移動・落下
	velocity_ = {-GetParameters().walkSpeed, 0, 0};
	isFalling_ = false;
	fallSpeed_ = 0.0f;

	// HP・ダメージ
	hp_ = GetParameters().maxHp;
	isDead_ = false;
	invincibleTimer_ = 0;
	knockbackVelocity_ = {0, 0, 0};

	// アニメーション・状態管理
	walkTimer_ = 0.0f;
	stateTimer_ = 0.0f;
	state_ = std::make_unique<EnemyMovingState>();
}

void Enemy::Update(const Player* player) {

	if (!state_) {
		return;
	}

	// 無敵時間カウント
	if (state_->IsInvincible()) {
		if (invincibleTimer_ > 0) {
			invincibleTimer_--;
		}
	}

	// 現在の状態を更新
	bool shouldContinue = state_->Update(*this, player);

	if (!shouldContinue) {
		WorldTransformUpdate(worldTransform_);
		return;
	}

	// 首フリフリ等の処理
	if (state_->CanTurnHead() && std::abs(knockbackVelocity_.x) < GetParameters().knockbackTurnThreshold) {

		const float t = stateTimer_;

		worldTransform_.rotation_.y = GetParameters().baseAngle + std::sin(t * GetParameters().neckRollSpeed) * GetParameters().neckRollAngle;

		worldTransform_.rotation_.x = std::sin(t * GetParameters().neckNodSpeed) * GetParameters().neckNodAngle;

		worldTransform_.translation_.x += std::sin(t * GetParameters().bodySwaySpeed) * GetParameters().bodySwayAmount;

	} else if (std::abs(knockbackVelocity_.x) >= GetParameters().knockbackTurnThreshold) {

		// ノックバック時は向き固定
		worldTransform_.rotation_.y = GetParameters().baseAngle + std::numbers::pi_v<float>;

		worldTransform_.rotation_.x = 0.0f;

	} else {

		// 停止中に首角度を戻す
		worldTransform_.rotation_.y = Lerp(worldTransform_.rotation_.y, GetParameters().baseAngle, GetParameters().returnSpeed);

		worldTransform_.rotation_.x = Lerp(worldTransform_.rotation_.x, 0.0f, GetParameters().returnSpeed);
	}

	worldTransform_.scale_ = {GetParameters().width, GetParameters().height, GetParameters().width};

	WorldTransformUpdate(worldTransform_);
}

void Enemy::Draw() { model_->Draw(worldTransform_, *camera_); }

KamataEngine::Vector3 Enemy::GetWorldPosition() const {

	// ワールド座標を入れる変数
	Vector3 worldPos;
	// ワールド行列の平行移動成分を取得（ワールド座標）
	worldPos.x = worldTransform_.matWorld_.m[3][0];
	worldPos.y = worldTransform_.matWorld_.m[3][1];
	worldPos.z = worldTransform_.matWorld_.m[3][2];

	return worldPos;
}

AABB Enemy::GetAABB() const {
	Vector3 worldPos = GetWorldPosition();

	AABB aabb;

	aabb.min = {worldPos.x - GetParameters().width / 2.0f, worldPos.y - GetParameters().height / 2.0f, worldPos.z - GetParameters().width / 2.0f};
	aabb.max = {worldPos.x + GetParameters().width / 2.0f, worldPos.y + GetParameters().height / 2.0f, worldPos.z + GetParameters().width / 2.0f};

	return aabb;
}

void Enemy::OnCollision(const Player* player) { (void)player; }

bool Enemy::OnHit(const Player* player, int damage, bool isChargedAttack) {

	if (isDead_ || invincibleTimer_ > 0) {
		return false;
	}

	hp_ -= damage;

	// 攻撃方向
	float dir = (player->GetLRDirection() == Player::LRDirection::kRight) ? 1.0f : -1.0f;

	// ノックバックは共通パラメータを基準にし、強い攻撃に倍率をかける。
	float knockbackPower = GetParameters().knockbackPower;

	if (player->GetAttackComboStep() == 3) {
		knockbackPower *= GetParameters().comboFinishKnockbackMultiplier;
	}

	if (isChargedAttack) {
		knockbackPower *= GetParameters().chargedKnockbackMultiplier;
	}

	knockbackVelocity_.x = dir * knockbackPower;

	invincibleTimer_ = GetParameters().invincibleFrame;

	if (hp_ <= 0) {
		isDead_ = true;
		ChangeState(std::make_unique<EnemyDeadState>());
	}

	return true;
}

// 左右の壁との当たり判定
void Enemy::CheckMapCollisionX(float& moveX) {

	// マップが設定されていなければ処理しない
	if (mapChipField_ == nullptr) {
		return;
	}

	// 移動方向によって判定する
	if (moveX > 0.0f) {

		// 右側の壁を調べる
		for (int i = 0; i < 2; i++) {

			float offsetY = (i == 0) ? -GetParameters().height / 2.0f : GetParameters().height / 2.0f;

			Vector3 checkPosition = worldTransform_.translation_ + Vector3(moveX + GetParameters().width / 2.0f, offsetY, 0);

			MapChipField::IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(checkPosition);

			if (mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex) == MapChipType::kBlock) {

				MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);

				moveX = rect.left - worldTransform_.translation_.x - (GetParameters().width / 2.0f + GetParameters().blank);

				break;
			}
		}

	} else if (moveX < 0.0f) {

		// 左側の壁を調べる
		for (int i = 0; i < 2; i++) {

			float offsetY = (i == 0) ? -GetParameters().height / 2.0f : GetParameters().height / 2.0f;

			Vector3 checkPosition = worldTransform_.translation_ + Vector3(moveX - GetParameters().width / 2.0f, offsetY, 0);

			MapChipField::IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(checkPosition);

			if (mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex) == MapChipType::kBlock) {

				MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);

				moveX = rect.right - worldTransform_.translation_.x + (GetParameters().width / 2.0f + GetParameters().blank);

				break;
			}
		}
	}
}

// 進行方向の先に床があるか確認
bool Enemy::HasFloorAhead(float moveX) {

	if (mapChipField_ == nullptr) {
		return true;
	}

	if (moveX == 0.0f) {
		return true;
	}

	// 移動方向
	float direction = 1.0f;

	if (moveX < 0.0f) {
		direction = -1.0f;
	}

	// 敵の進行方向の足元を調べる
	Vector3 checkPosition = worldTransform_.translation_;

	checkPosition.x += moveX + direction * (GetParameters().width / 2.0f);
	checkPosition.y -= GetParameters().height / 2.0f + GetParameters().floorAheadDistance;

	// マップチップの番号を取得
	MapChipField::IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(checkPosition);

	// マップの範囲外なら床がない
	if (indexSet.xIndex >= mapChipField_->GetNumBlockHorizontal() || indexSet.yIndex >= mapChipField_->GetNumBlockVertical()) {
		return false;
	}

	// 足元にブロックがあるか確認
	MapChipType mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);

	return mapChipType == MapChipType::kBlock;
}