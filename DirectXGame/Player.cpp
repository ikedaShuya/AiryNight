#include "Player.h"
#include "PlayerHpObserver.h"
#include "PlayerState.h"

#include <cassert>
#include <memory>
#include <numbers>
#include <utility>

using namespace KamataEngine;

// ============================================================
// 初期化・更新・描画
// ============================================================

// 初期化
void Player::Initialize(Model* model, Model* swordModel, Camera* camera, const Vector3& position) {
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

// 停止状態の更新
void Player::UpdateStoppedState() {
	velocity_ = {};
	isAttacking_ = false;

	WorldTransformUpdate(worldTransform_);
	WorldTransformUpdate(swordWorldTransform_);
}

// プレイヤーの基本行動更新
void Player::UpdatePlayerAction() {
	UpdateMovement();
	UpdateAttack();
}

void Player::Update() {

	if (!state_) {
		state_ = std::make_unique<PlayerNormalState>();
	}

	// ゲーム開始演出中は操作・物理処理を停止する
	if (!isControllable_) {
		UpdateStoppedState();
		return;
	}

	// 入力処理
	UpdateInput();

	// 状態更新
	std::unique_ptr<PlayerState> nextState = state_->Update(*this);

	if (nextState) {
		state_ = std::move(nextState);
	}

	// 死亡状態
	if (state_->IsDead()) {
		UpdateStoppedState();
		return;
	}

	if (damageCoolTime_ > 0) {
		damageCoolTime_--;
	}

	// ワールド変換更新
	UpdateTransform();
}

void Player::Draw() {

	// 3Dモデルを描画
	model_->Draw(worldTransform_, *camera_);

	modelSword_->Draw(swordWorldTransform_, *camera_);
}

// ============================================================
// HP監視
// ============================================================

void Player::AddHpObserver(PlayerHpObserver* observer) {
	if (observer == nullptr) {
		return;
	}

	observers_.push_back(observer);
	observer->OnHpChanged(hp_, maxHp_);
}