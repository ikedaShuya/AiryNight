#include "GameStartEffect.h"
#include <memory>

using namespace KamataEngine;

// ステージ確認状態
void GameStartStagePreviewState::Update(GameStartEffect& effect) {
	effect.countdownNumber_ = 0;

	if (effect.timer_ >= effect.stagePreviewFrame_) {
		effect.ChangeState(std::make_unique<GameStartCountdownState>());
	}
}

// カウントダウン状態
void GameStartCountdownState::Update(GameStartEffect& effect) {
	int countdownTimer = effect.timer_ - effect.stagePreviewFrame_;

	int oneCountFrame = effect.countdownFrame_ / 3;

	if (countdownTimer < oneCountFrame) {
		effect.countdownNumber_ = 3;
	} else if (countdownTimer < oneCountFrame * 2) {
		effect.countdownNumber_ = 2;
	} else if (countdownTimer < effect.countdownFrame_) {
		effect.countdownNumber_ = 1;
	}

	if (effect.timer_ >= effect.stagePreviewFrame_ + effect.countdownFrame_) {
		effect.ChangeState(std::make_unique<GameStartGoState>());
	}
}

// GO表示状態
void GameStartGoState::Update(GameStartEffect& effect) { effect.countdownNumber_ = 4; }

// 状態変更
void GameStartEffect::ChangeState(std::unique_ptr<GameStartEffectState> newState) { nextState_ = std::move(newState); }

// 初期化
void GameStartEffect::Initialize() {

	// カウントダウン画像を読み込む
	countdown3Sprite_.reset(Sprite::Create(TextureManager::Load("countdown_3.png"), {640.0f, 360.0f}));
	countdown2Sprite_.reset(Sprite::Create(TextureManager::Load("countdown_2.png"), {640.0f, 360.0f}));
	countdown1Sprite_.reset(Sprite::Create(TextureManager::Load("countdown_1.png"), {640.0f, 360.0f}));
	countdownGoSprite_.reset(Sprite::Create(TextureManager::Load("countdown_go.png"), {640.0f, 360.0f}));

	// 画像の中心を画面中央に合わせる
	countdown3Sprite_->SetAnchorPoint({0.5f, 0.5f});
	countdown2Sprite_->SetAnchorPoint({0.5f, 0.5f});
	countdown1Sprite_->SetAnchorPoint({0.5f, 0.5f});
	countdownGoSprite_->SetAnchorPoint({0.5f, 0.5f});

	state_ = std::make_unique<GameStartStagePreviewState>();
}

// 更新
void GameStartEffect::Update() {

	if (timer_ < stagePreviewFrame_ + countdownFrame_ + goFrame_) {
		timer_++;
	}

	if (state_) {
		state_->Update(*this);
	}

	if (nextState_) {
		state_ = std::move(nextState_);
	}

	if (timer_ >= stagePreviewFrame_ + countdownFrame_ + goFrame_) {
		countdownNumber_ = 0;
	}
}

void GameStartEffect::Restart() {
	timer_ = 0;
	countdownNumber_ = 0;

	state_ = std::make_unique<GameStartStagePreviewState>();
	nextState_.reset();
}

// 描画
void GameStartEffect::Draw() {

	if (countdownNumber_ == 3) {
		countdown3Sprite_->Draw();
	} else if (countdownNumber_ == 2) {
		countdown2Sprite_->Draw();
	} else if (countdownNumber_ == 1) {
		countdown1Sprite_->Draw();
	} else if (countdownNumber_ == 4) {
		countdownGoSprite_->Draw();
	}
}

// パラメータ初期化
void GameStartEffect::ResetParameters() {
	stagePreviewFrame_ = 60;
	countdownFrame_ = 180;
	goFrame_ = 30;
}