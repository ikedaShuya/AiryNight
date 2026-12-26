#include "GameStartEffect.h"
#include <memory>

using namespace KamataEngine;

// ステージ確認状態
void GameStartStagePreviewState::Update(GameStartEffect& effect) {
	effect.countdownNumber_ = 0;

	if (effect.timer_ < effect.stagePreviewFrame_) {
		return;
	}

	effect.ChangeState(std::make_unique<GameStartCountdownState>());
}

// カウントダウン状態
void GameStartCountdownState::Update(GameStartEffect& effect) {
	const int countdownTimer = effect.timer_ - effect.stagePreviewFrame_;
	const int oneCountFrame = effect.countdownFrame_ / 3;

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
	const Vector2 screenCenter = {640.0f, 360.0f};
	const Vector2 anchorPoint = {0.5f, 0.5f};

	// カウントダウン画像を読み込む
	countdown3Sprite_.reset(Sprite::Create(TextureManager::Load("countdown_3.png"), screenCenter));
	countdown2Sprite_.reset(Sprite::Create(TextureManager::Load("countdown_2.png"), screenCenter));
	countdown1Sprite_.reset(Sprite::Create(TextureManager::Load("countdown_1.png"), screenCenter));
	countdownGoSprite_.reset(Sprite::Create(TextureManager::Load("countdown_go.png"), screenCenter));

	// 画像の中心を画面中央に合わせる
	countdown3Sprite_->SetAnchorPoint(anchorPoint);
	countdown2Sprite_->SetAnchorPoint(anchorPoint);
	countdown1Sprite_->SetAnchorPoint(anchorPoint);
	countdownGoSprite_->SetAnchorPoint(anchorPoint);

	// 初期状態を設定
	state_ = std::make_unique<GameStartStagePreviewState>();
	nextState_.reset();

	timer_ = 0;
	countdownNumber_ = 0;
}

// 更新
void GameStartEffect::Update() {
	const int totalFrame = stagePreviewFrame_ + countdownFrame_ + goFrame_;

	// 演出タイマー更新
	if (timer_ < totalFrame) {
		timer_++;
	}

	// 現在の状態を更新
	if (state_) {
		state_->Update(*this);
	}

	// 次の状態へ切り替え
	if (nextState_) {
		state_ = std::move(nextState_);
	}

	// 演出終了後は表示を消す
	if (timer_ >= totalFrame) {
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

	// カウントダウン番号とスプライトの対応表
	struct CountdownSpriteData {
		int number;
		KamataEngine::Sprite* sprite;
	};

	const CountdownSpriteData countdownSprites[] = {
	    {3, countdown3Sprite_.get() },
	    {2, countdown2Sprite_.get() },
	    {1, countdown1Sprite_.get() },
	    {4, countdownGoSprite_.get()},
	};

	// 対応するスプライトを描画
	for (const CountdownSpriteData& data : countdownSprites) {
		if (countdownNumber_ == data.number) {
			data.sprite->Draw();
			break;
		}
	}
}

// パラメータ初期化
void GameStartEffect::ResetParameters() {
	stagePreviewFrame_ = 60;
	countdownFrame_ = 180;
	goFrame_ = 30;

	Restart();
}