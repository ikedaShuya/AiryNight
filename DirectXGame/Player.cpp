#define NOMINMAX
#include "Player.h"
#include "MapChipField.h"
#include "PlayerCommand.h"
#include "ParticleManager.h"
#include <algorithm>
#include <numbers>
#include <cassert>
#include <utility>
#include <cmath>
#include <string>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace KamataEngine;

// 通常状態
std::unique_ptr<PlayerState> PlayerNormalState::Update(Player& player) {

	if (player.IsDead()) {
		return std::make_unique<PlayerDeadState>();
	}

	player.UpdateMovement();
	player.UpdateAttack();

	if (player.IsAttacking()) {
		return std::make_unique<PlayerAttackState>();
	}

	return nullptr;
}

// 攻撃状態
std::unique_ptr<PlayerState> PlayerAttackState::Update(Player& player) {

	if (player.IsDead()) {
		return std::make_unique<PlayerDeadState>();
	}

	player.UpdateMovement();
	player.UpdateAttack();

	if (!player.IsAttacking()) {
		return std::make_unique<PlayerNormalState>();
	}

	return nullptr;
}

// 死亡状態
std::unique_ptr<PlayerState> PlayerDeadState::Update(Player& player) {
	(void)player;
	return nullptr;
}

void Player::Initialize(Model* model, Model* swordModel, Camera* camera, const Vector3& position) { // NULLポインタチェック
	assert(model);
	assert(swordModel);
	assert(camera);

	// 引数として受け取ったデータをメンバ変数に記録する
	model_ = model;
	modelSword_ = swordModel;
	camera_ = camera;

	swordScale_ = Vector3(2.0f, 2.0f, 2.0f);

	// ワールド変換の初期化
	worldTransform_.Initialize();
	swordWorldTransform_.Initialize();
	worldTransform_.translation_ = position;
	swordWorldTransform_.translation_ = position;
	worldTransform_.rotation_.y = std::numbers::pi_v<float> / 2.0f;
	swordWorldTransform_.scale_ = swordScale_;

	state_ = std::make_unique<PlayerNormalState>();
}

void Player::Update() {

	if (!state_) {
		state_ = std::make_unique<PlayerNormalState>();
	}

	// ゲーム開始演出中は操作・物理処理を停止する
	if (!isControllable_) {
		velocity_ = {};
		isAttacking_ = false;

		WorldTransformUpdate(worldTransform_);
		WorldTransformUpdate(swordWorldTransform_);
		return;
	}

	// コマンドを生成
	MoveLeftCommand moveLeftCommand;
	MoveRightCommand moveRightCommand;
	JumpCommand jumpCommand;
	DashCommand dashCommand;

	// キー入力に応じてコマンドを実行
	if (Input::GetInstance()->PushKey(DIK_A)) {
		moveLeftCommand.Execute(*this);
	}

	if (Input::GetInstance()->PushKey(DIK_D)) {
		moveRightCommand.Execute(*this);
	}

	if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
		jumpCommand.Execute(*this);
	}

	// Jキーの長押し・離した瞬間を判定
	bool isJPressed = Input::GetInstance()->PushKey(DIK_J);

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

	if (isJPressed && isChargingAttack_) {

		if (chargeTimer_ < kChargeMaxFrame) {
			chargeTimer_++;
		}

		if (chargeParticleManager_) {

			bool isMaxCharge = chargeTimer_ >= kChargeMaxFrame;

			int interval = 3;

			if (isMaxCharge) {
				interval = 2;
			}

			if (chargeTimer_ % interval == 0) {

				float angle = static_cast<float>(chargeTimer_) * 0.9f;
				float radius = 1.5f;

				float offsetX = std::cos(angle) * radius;
				float offsetY = std::sin(angle) * radius;

				KamataEngine::Vector3 position = worldTransform_.translation_;
				position.x += offsetX;
				position.y += offsetY;

				float chargeRate = static_cast<float>(chargeTimer_) / static_cast<float>(kChargeMaxFrame);

				float speed = 0.06f + chargeRate * 0.06f;

				KamataEngine::Vector3 velocity = {-offsetX / radius * speed, -offsetY / radius * speed, 0.0f};

				KamataEngine::Vector3 acceleration = {};

				float particleScale = 0.08f + chargeRate * 0.10f;

				if (isMaxCharge) {
					particleScale = 0.24f;
				}

				KamataEngine::Vector3 scale = {particleScale, particleScale, particleScale};

				KamataEngine::Vector3 rotationVelocity = {0.0f, 0.0f, 0.08f};

				chargeParticleManager_->AddParticle(position, velocity, acceleration, scale, rotationVelocity, 20);
			}
		}
	}

	// Jキーを離した瞬間
	if (!isJPressed && wasJPressed_ && isChargingAttack_) {

		if (chargeTimer_ >= kChargeMinFrame) {

			requestChargedAttack_ = true;

			// 溜め攻撃の放出エフェクト
			if (chargeParticleManager_) {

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

					KamataEngine::Vector3 position = worldTransform_.translation_;

					position.x += std::cos(angle) * 0.5f;
					position.y += std::sin(angle) * 0.5f;

					KamataEngine::Vector3 velocity = {std::cos(angle) * particleSpeed, std::sin(angle) * particleSpeed, 0.0f};

					KamataEngine::Vector3 acceleration = {};

					KamataEngine::Vector3 scale = {particleScale, particleScale, particleScale};

					KamataEngine::Vector3 rotationVelocity = {0.0f, 0.0f, 0.12f};

					chargeParticleManager_->AddParticle(position, velocity, acceleration, scale, rotationVelocity, 25);
				}
			}

		} else {
			requestAttack_ = true;
		}

		isChargingAttack_ = false;
		chargeTimer_ = 0;
	}

	wasJPressed_ = isJPressed;

	// ダッシュ
	if (Input::GetInstance()->TriggerKey(DIK_LSHIFT)) {
		dashCommand.Execute(*this);
	}

	// 状態更新
	std::unique_ptr<PlayerState> nextState = state_->Update(*this);

	if (nextState) {
		state_ = std::move(nextState);
	}

	// 死亡状態
	if (state_->IsDead()) {
		velocity_ = {};
		isAttacking_ = false;

		WorldTransformUpdate(worldTransform_);
		WorldTransformUpdate(swordWorldTransform_);
		return;
	}

	if (damageCoolTime_ > 0) {
		damageCoolTime_--;
	}

	swordWorldTransform_.translation_ = worldTransform_.translation_ + Vector3((lrDirection_ == LRDirection::kRight ? 1 : -1) * swordOffsetX_, 0.0f, 0.0f);

	// 旋回制御
	if (turnTimer_ > 0.0f) {

		turnTimer_ = std::max(turnTimer_ - (1.0f / 60.0f), 0.0f);

		float destinationRotationYTable[] = {std::numbers::pi_v<float> / 2.0f, std::numbers::pi_v<float> * 3.0f / 2.0f};

		float destinationRotationY = destinationRotationYTable[static_cast<uint32_t>(lrDirection_)];

		worldTransform_.rotation_.y = EaseInOut(destinationRotationY, turnFirstRotationY_, turnTimer_ / timeTurn_);
	}

	WorldTransformUpdate(worldTransform_);
	WorldTransformUpdate(swordWorldTransform_);
}

void Player::Draw() {

	// 3Dモデルを描画
	model_->Draw(worldTransform_, *camera_);

	modelSword_->Draw(swordWorldTransform_, *camera_);
}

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

Vector3 Player::GetWorldPosition() const {

	// ワールド座標を入れる変数
	Vector3 worldPos{};
	// ワールド行列の平行移動成分を取得
	worldPos.x = worldTransform_.matWorld_.m[3][0];
	worldPos.y = worldTransform_.matWorld_.m[3][1];
	worldPos.z = worldTransform_.matWorld_.m[3][2];

	return worldPos;
}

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

AABB Player::GetAttackAABB() const {

	Vector3 pos = GetWorldPosition();

	// 向きによって前方に出す
	float dir = (lrDirection_ == LRDirection::kRight) ? 1.0f : -1.0f;

	Vector3 center{};
	center.x = pos.x + dir * attackOffset_;
	center.y = pos.y;
	center.z = pos.z;

	AABB aabb{};
	aabb.min = {center.x - attackWidth_ / 2.0f, center.y - attackHeight_ / 2.0f, center.z - attackWidth_ / 2.0f};

	aabb.max = {center.x + attackWidth_ / 2.0f, center.y + attackHeight_ / 2.0f, center.z + attackWidth_ / 2.0f};

	return aabb;
}

void Player::CheckMapCollision(CollisionMapInfo& info) {
	CheckMapCollisionUp(info);
	CheckMapCollisionDown(info);
	CheckMapCollisionRight(info);
	CheckMapCollisionLeft(info);
}

void Player::CheckMapCollisionUp(CollisionMapInfo& info) {

	// 上昇あり？
	if (info.move.y <= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, kNumCorner> positionsNew{};

	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;
	// 真上の当たり判定を行う
	bool hit = false;
	// 左上点の判定
	MapChipField::IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex + 1);
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	// 右上点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex + 1);
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	// ブロックにヒット？
	if (hit) {
		// めり込みを排除する方向に移動量を設定する
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(0, +height_ / 2.0f, 0));

		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(0, +height_ / 2.0f, 0));

		if (indexSetNow.yIndex != indexSet.yIndex) {
			// めり込み先ブロックの範囲矩形
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.y = std::max(0.0f, rect.bottom - worldTransform_.translation_.y - (height_ / 2.0f + collisionBlank_));
			// 天井に当たったことを記録する
			info.ceiling = true;
		}
	}
}

void Player::CheckMapCollisionDown(CollisionMapInfo& info) {

	// 下降あり？
	if (info.move.y >= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, kNumCorner> positionsNew{};

	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;
	// 真上の当たり判定を行う
	bool hit = false;
	// 左下点の判定
	MapChipField::IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex - 1);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	// 右下点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex - 1);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	// ブロックにヒット？
	if (hit) {
		// めり込みを排除する方向に移動量を設定する
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(0, -height_ / 2.0f, 0));

		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(0, -height_ / 2.0f, 0));

		if (indexSetNow.yIndex != indexSet.yIndex) {
			//  めり込み先ブロックの範囲矩形
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.y = std::min(0.0f, rect.top - worldTransform_.translation_.y + (height_ / 2.0f + collisionBlank_));
			// 天井に当たったことを記録する
			info.landing = true;
		}
	}
}

void Player::CheckMapCollisionRight(CollisionMapInfo& info) {

	// 右移動あり？
	if (info.move.x <= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, kNumCorner> positionsNew{};

	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;
	// 真上の当たり判定を行う
	bool hit = false;

	// 右上点の判定
	MapChipField::IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex - 1, indexSet.yIndex);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	// 右下点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex - 1, indexSet.yIndex);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	// ブロックにヒット？
	if (hit) {
		// めり込みを排除する方向に移動量を設定する
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(+width_ / 2.0f, 0, 0));

		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(+width_ / 2.0f, 0, 0));

		if (indexSetNow.xIndex != indexSet.xIndex) {
			// めり込み先ブロックの範囲矩形
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.x = std::max(0.0f, rect.left - worldTransform_.translation_.x - (width_ / 2.0f + collisionBlank_));
			// 壁に当たったことを判定結果に記録する
			info.hitWall = true;
			info.hitRightWall = true;
		}
	}
}

void Player::CheckMapCollisionLeft(CollisionMapInfo& info) {

	// 右移動あり？
	if (info.move.x >= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, kNumCorner> positionsNew{};

	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;
	// 真上の当たり判定を行う
	bool hit = false;

	// 左上点の判定
	MapChipField::IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex + 1, indexSet.yIndex);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}


	// 左下点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex + 1, indexSet.yIndex);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	// ブロックにヒット？
	if (hit) {
		// めり込みを排除する方向に移動量を設定する
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(-width_ / 2.0f, 0, 0));

		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(-width_ / 2.0f, 0, 0));

		if (indexSetNow.xIndex != indexSet.xIndex) {
			// めり込み先ブロックの範囲矩形
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.x = std::max(0.0f, rect.right - worldTransform_.translation_.x - (width_ / 2.0f + collisionBlank_));
			// 壁に当たったことを判定結果に記録する
			info.hitWall = true;
			info.hitLeftWall = true;
		}
	}
}

Vector3 Player::CornerPosition(const Vector3& center, Corner corner) {

	Vector3 offsetTable[kNumCorner] = {
	    {+width_ / 2.0f, -height_ / 2.0f, 0}, // kRightBottom
	    {-width_ / 2.0f, -height_ / 2.0f, 0}, // kLeftBottom
	    {+width_ / 2.0f, +height_ / 2.0f, 0}, // kRightTop
	    {-width_ / 2.0f, +height_ / 2.0f, 0}  // kLeftTop
	};

	return center + offsetTable[static_cast<uint32_t>(corner)];
}

void Player::UpdateOnGround(const CollisionMapInfo& info) {

	if (onGround_) {

		if (velocity_.y > 0.0f) {
			onGround_ = false;
		} else {

			// 移動後の4つの角の座標
			std::array<Vector3, kNumCorner> positionsNew{};

			for (uint32_t i = 0; i < positionsNew.size(); ++i) {
				positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
			}

			MapChipType mapChipType;
			// 真下の当たり判定を行う
			bool hit = false;
			// 左下点の判定
			MapChipField::IndexSet indexSet;
			indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom] + Vector3(0, groundSearchHeight_, 0));
			mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
			if (mapChipType == MapChipType::kBlock) {
				hit = true;
			}

			// 右下点の判定
			indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom] + Vector3(0, groundSearchHeight_, 0));
			mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
			if (mapChipType == MapChipType::kBlock) {
				hit = true;
			}

			// 落下なら空中状態に切り替え
			if (!hit) {
				// 空中状態に切り替える
				onGround_ = false;
			}
		}

	} else {

		// 着地フラグ
		if (info.landing && velocity_.y <= 0.0f) {
			// 着地状態に切り替える（落下を止める）
			// 着地時にX速度を減衰
			velocity_.x *= (1.0f - attenuationLanding_);
			velocity_.x *= (1.0f - kAttenuationLanding);
			// Y速度をゼロにする
			velocity_.y = 0.0f;
			jumpCount_ = 0;
		}
	}
}

void Player::UpdateOnWall(const CollisionMapInfo& info) {
	// 壁接触状態を更新
	isTouchingRightWall_ = info.hitRightWall;
	isTouchingLeftWall_ = info.hitLeftWall;

	if (!info.hitWall) {
		return;
		velocity_.x *= (1.0f - kAttenuationWall);
	}
	// 壁接触による横方向の減速
	velocity_.x *= (1.0f - attenuationWall_);

	// 空中で落下中なら壁滑り
	if (!onGround_ && velocity_.y < 0.0f) {
		velocity_.y *= wallFallRate_;
		if (velocity_.y < -kWallSlideSpeed) {
			velocity_.y = -kWallSlideSpeed;
		}
	}
}
}

AABB Player::GetSwordAABB() const {

	Vector3 pos = swordWorldTransform_.translation_;
	Vector3 scale = swordWorldTransform_.scale_;

	float dir = (lrDirection_ == LRDirection::kRight) ? 1.0f : -1.0f;
	float swordWidth = swordHitboxWidth_ * scale.y;
	float swordHeight = swordHitboxHeight_ * scale.z;
	float swordDepth = swordHitboxDepth_ * scale.z;
	Vector3 center{};
	AABB aabb{};
	float swordDepth = 0.15f * scale.z; // 深さはz方向のスケールで調整

		float angleZ = swordWorldTransform_.rotation_.z;
		Vector3 forward = Vector3(dir * std::cos(angleZ), 0.0f, 0.0f);

	// 剣の中心を少し手前にずらす（剣先すぎると当たらないので）
	Vector3 center = pos + forward * (swordLength * 0.25f);

	AABB aabb{};

	aabb.min = {center.x - swordWidth / 2.0f, center.y - swordHeight / 2.0f, center.z - swordDepth / 2.0f};

	aabb.max = {center.x + swordWidth / 2.0f, center.y + swordHeight / 2.0f, center.z + swordDepth / 2.0f};

	return aabb;
}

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

Vector3 Player::GetHeadWorldPosition() const {
	AABB aabb = GetAABB();
	return {(aabb.min.x + aabb.max.x) * 0.5f, aabb.max.y, (aabb.min.z + aabb.max.z) * 0.5f};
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

#ifdef USE_IMGUI

bool Player::DrawDebugGui() {

	bool changed = false;

	int oldHp = hp_;
	int oldMaxHp = maxHp_;

	// 項目名とスライダーの開始位置を統一
	const float labelWidth = 135.0f;

	// Float用スライダー
	auto DrawFloat = [&](const char* label, const char* id, float* value, float min, float max, float defaultValue, const char* format) {
		ImGui::AlignTextToFramePadding();
		ImGui::Text("%s", label);
		ImGui::SameLine(labelWidth);

		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 65.0f);

		if (ImGui::SliderFloat(id, value, min, max, format)) {
			changed = true;
		}

		ImGui::SameLine();

		std::string resetId = std::string("Reset") + id;
		if (ImGui::Button(resetId.c_str(), ImVec2(60, 0))) {
			*value = defaultValue;
			changed = true;
		}
	};

	// Int用スライダー
	auto DrawInt = [&](const char* label, const char* id, int* value, int min, int max, int defaultValue) {
		ImGui::AlignTextToFramePadding();
		ImGui::Text("%s", label);
		ImGui::SameLine(labelWidth);

		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 65.0f);

		if (ImGui::SliderInt(id, value, min, max)) {
			changed = true;
		}

		ImGui::SameLine();

		std::string resetId = std::string("Reset") + id;
		if (ImGui::Button(resetId.c_str(), ImVec2(60, 0))) {
			*value = defaultValue;
			changed = true;
		}
	};

	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "PLAYER PARAMETERS");
	ImGui::Separator();
	ImGui::Spacing();

	ImGui::Columns(2, "PlayerDebugColumns", false);

	// 左列：移動
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "MOVEMENT");
	ImGui::Separator();

	DrawFloat("Acceleration", "##Acceleration", &acceleration_, 0.0f, 0.1f, 0.045f, "%.3f");
	DrawFloat("Attenuation", "##Attenuation", &attenuation_, 0.0f, 1.0f, 0.22f, "%.2f");
	DrawFloat("Max Run Speed", "##MaxRunSpeed", &limitRunSpeed_, 0.0f, 0.5f, 0.22f, "%.3f");
	DrawFloat("Turn Time", "##TurnTime", &timeTurn_, 0.01f, 1.0f, 0.16f, "%.2f");
	DrawFloat("Landing Attenuation", "##LandingAttenuation", &attenuationLanding_, 0.0f, 1.0f, 0.03f, "%.2f");
	DrawFloat("Wall Attenuation", "##WallAttenuation", &attenuationWall_, 0.0f, 1.0f, 0.2f, "%.2f");
	DrawFloat("Ground Search Height", "##GroundSearchHeight", &groundSearchHeight_, 0.0f, 0.5f, 0.06f, "%.2f");
	DrawFloat("Collision Blank", "##CollisionBlank", &collisionBlank_, 0.0f, 0.2f, 0.04f, "%.3f");
	DrawFloat("Wall Fall Rate", "##WallFallRate", &wallFallRate_, 0.0f, 1.0f, 0.9f, "%.2f");

	ImGui::Spacing();

	// ジャンプ
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "JUMP");
	ImGui::Separator();

	DrawFloat("Gravity", "##Gravity", &gravityAcceleration_, 0.0f, 0.1f, 0.040f, "%.3f");
	DrawFloat("Max Fall Speed", "##MaxFallSpeed", &limitFallSpeed_, 0.0f, 1.0f, 0.48f, "%.3f");
	DrawFloat("Jump Power", "##JumpPower", &jumpAcceleration_, 0.0f, 1.0f, 0.52f, "%.3f");
	DrawInt("Jump Buffer", "##JumpBufferFrame", &jumpBufferFrame_, 0, 30, 8);
	DrawInt("Max Jump Count", "##MaxJumpCount", &maxJumpCount_, 1, 5, 2);
	DrawFloat("Second Jump Fall Rate", "##SecondJumpFallRate", &secondJumpFallRate_, 0.0f, 1.0f, 0.98f, "%.2f");
	DrawFloat("Second Jump Power Rate", "##SecondJumpPowerRate", &secondJumpPowerRate_, 0.1f, 2.0f, 1.0f, "%.2f");

	// 右列
	ImGui::NextColumn();

	// プレイヤーサイズ
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "PLAYER SIZE");
	ImGui::Separator();

	DrawFloat("Width", "##Width", &width_, 0.1f, 2.0f, 0.8f, "%.2f");
	DrawFloat("Height", "##Height", &height_, 0.1f, 2.0f, 0.8f, "%.2f");

	ImGui::Spacing();

	// 攻撃
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "ATTACK");
	ImGui::Separator();

	DrawInt("Duration", "##AttackFrame", &attackFrame_, 1, 60, 12);
	DrawFloat("Attack Width", "##AttackWidth", &attackWidth_, 0.1f, 5.0f, 1.6f, "%.2f");
	DrawFloat("Attack Height", "##AttackHeight", &attackHeight_, 0.1f, 5.0f, 1.6f, "%.2f");
	DrawFloat("Attack Offset", "##AttackOffset", &attackOffset_, 0.0f, 3.0f, 0.7f, "%.2f");
	DrawFloat("Sword Offset", "##SwordOffset", &swordOffsetX_, 0.0f, 3.0f, 1.3f, "%.2f");
	DrawFloat("Sword Hitbox Length", "##SwordHitboxLength", &swordHitboxLength_, 0.1f, 3.0f, 1.0f, "%.2f");
	DrawFloat("Sword Hitbox Width", "##SwordHitboxWidth", &swordHitboxWidth_, 0.1f, 2.0f, 0.3f, "%.2f");
	DrawFloat("Sword Hitbox Height", "##SwordHitboxHeight", &swordHitboxHeight_, 0.1f, 3.0f, 0.8f, "%.2f");
	DrawFloat("Sword Hitbox Depth", "##SwordHitboxDepth", &swordHitboxDepth_, 0.1f, 2.0f, 0.15f, "%.2f");
	DrawFloat("Sword Hitbox Center", "##SwordHitboxCenter", &swordHitboxCenterRate_, 0.0f, 1.0f, 0.25f, "%.2f");

	ImGui::Spacing();

	// HP
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "HP");
	ImGui::Separator();

	DrawInt("Max HP", "##MaxHP", &maxHp_, 1, 100, 20);

	if (hp_ > maxHp_) {
		hp_ = maxHp_;
	}

	DrawInt("Current HP", "##CurrentHP", &hp_, 0, maxHp_, 20);

	if (hp_ > maxHp_) {
		hp_ = maxHp_;
	}

	ImGui::Spacing();

	if (ImGui::Button("Recover HP", ImVec2(120, 25))) {
		hp_ = maxHp_;
		changed = true;
	}

	ImGui::Spacing();

	// ダメージ
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "DAMAGE");
	ImGui::Separator();

	DrawInt("Invincible Frames", "##DamageCoolTime", &damageCoolTimeFrame_, 0, 180, 60);

	ImGui::Columns(1);

	ImGui::Spacing();
	ImGui::Separator();

	// 初期値に戻す
	if (ImGui::Button("Reset Parameters", ImVec2(180, 30))) {
		acceleration_ = 0.045f;
		attenuation_ = 0.22f;
		limitRunSpeed_ = 0.22f;

		gravityAcceleration_ = 0.040f;
		limitFallSpeed_ = 0.48f;
		jumpAcceleration_ = 0.52f;
		jumpBufferFrame_ = 8;
		maxJumpCount_ = 2;

		width_ = 0.8f;
		height_ = 0.8f;

		attackFrame_ = 12;
		attackWidth_ = 1.6f;
		attackHeight_ = 1.6f;
		attackOffset_ = 0.7f;
		swordOffsetX_ = 1.3f;

		damageCoolTimeFrame_ = 60;

		maxHp_ = 20;
		hp_ = maxHp_;
		timeTurn_ = 0.16f;
		attenuationLanding_ = 0.03f;
		attenuationWall_ = 0.2f;
		secondJumpFallRate_ = 0.98f;
		groundSearchHeight_ = 0.06f;
		collisionBlank_ = 0.04f;
		wallFallRate_ = 0.9f;

		secondJumpPowerRate_ = 1.0f;

		swordHitboxLength_ = 1.0f;
		swordHitboxWidth_ = 0.3f;
		swordHitboxHeight_ = 0.8f;
		swordHitboxDepth_ = 0.15f;
		swordHitboxCenterRate_ = 0.25f;

		changed = true;
	}

	if (hp_ != oldHp || maxHp_ != oldMaxHp) {
		for (PlayerHpObserver* observer : observers_) {
			if (observer != nullptr) {
				observer->OnHpChanged(hp_, maxHp_);
			}
		}
	}

	return changed;
}

#endif