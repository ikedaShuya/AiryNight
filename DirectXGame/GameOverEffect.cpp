#include "GameOverEffect.h"
#include "GameOverEffectState.h"
#include <memory>

using namespace KamataEngine;

// 赤い衝撃演出状態
void GameOverEffectFlashState::Update(GameOverEffect& effect) {
	const float alpha = effect.flashAlpha_ * (1.0f - static_cast<float>(effect.timer_ - 1) / static_cast<float>(effect.flashFrame_));

	effect.fadeSprite_->SetColor({1.0f, 0.0f, 0.0f, alpha});

	// 赤い演出が終わったら暗転状態へ
	if (effect.timer_ >= effect.flashFrame_) {
		effect.ChangeState(std::make_unique<GameOverEffectFadeState>());
	}
}

// 黒い暗転演出状態
void GameOverEffectFadeState::Update(GameOverEffect& effect) {
	float alpha = static_cast<float>(effect.timer_ - effect.flashFrame_) / static_cast<float>(effect.gameOverFrame_ - effect.flashFrame_);

	if (alpha > 1.0f) {
		alpha = 1.0f;
	}

	effect.fadeSprite_->SetColor({0.0f, 0.0f, 0.0f, alpha});
}

// 状態変更
void GameOverEffect::ChangeState(std::unique_ptr<GameOverEffectState> newState) { nextState_ = std::move(newState); }

// 初期化
void GameOverEffect::Initialize() {
	// 暗転用スプライトを生成
	fadeSprite_.reset(Sprite::Create(TextureManager::Load("white1x1.png"), {0.0f, 0.0f}));

	// 画面全体を覆うサイズに設定
	fadeSprite_->SetSize({1280.0f, 720.0f});

	// 初期状態は透明
	fadeSprite_->SetColor({0.0f, 0.0f, 0.0f, 0.0f});
}

// 演出開始
void GameOverEffect::Start(const Camera& camera) {
	isPlaying_ = true;
	timer_ = 0;
	startFovY_ = camera.fovAngleY;

	state_ = std::make_unique<GameOverEffectFlashState>();
	nextState_.reset();
}

void GameOverEffect::Reset(Camera& camera) {
	isPlaying_ = false;
	timer_ = 0;

	// カメラの画角を元に戻す
	if (startFovY_ > 0.0f) {
		camera.fovAngleY = startFovY_;
		camera.UpdateMatrix();
	}

	// 状態を初期化
	state_.reset();
	nextState_.reset();

	// フェードを透明に戻す
	if (fadeSprite_ != nullptr) {
		fadeSprite_->SetColor({1.0f, 1.0f, 1.0f, 0.0f});
	}
}

// 更新
bool GameOverEffect::Update(Camera& camera) {
	if (!isPlaying_) {
		return false;
	}

	timer_++;

	// カメラをズームイン
	if (timer_ <= zoomFrame_) {
		const float t = static_cast<float>(timer_) / static_cast<float>(zoomFrame_);
		const float ease = t * t;

		camera.fovAngleY = startFovY_ * (1.0f - zoomAmount_ * ease);
	}

	camera.UpdateMatrix();

	// 現在の状態を更新
	if (state_) {
		state_->Update(*this);
	}

	// 状態変更を反映
	if (nextState_) {
		state_ = std::move(nextState_);
	}

	// 演出終了
	if (timer_ >= gameOverFrame_) {
		isPlaying_ = false;
		return true;
	}

	return false;
}

// 描画
void GameOverEffect::Draw() {
	if (isPlaying_) {
		fadeSprite_->Draw();
	}
}

// パラメータ初期化
void GameOverEffect::ResetParameters() {
	gameOverFrame_ = 90;
	flashFrame_ = 10;
	zoomFrame_ = 30;
	flashAlpha_ = 0.55f;
	zoomAmount_ = 0.35f;
}