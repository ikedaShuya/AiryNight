#include "ClearSceneEffect.h"
#include <cmath>
#include <numbers>

using namespace KamataEngine;

void ClearSceneEffect::Initialize() {

	// フラッシュ用スプライト
	clearFlashSprite_.reset(Sprite::Create(TextureManager::Load("white1x1.png"), {0.0f, 0.0f}));
	clearFlashSprite_->SetSize({1280.0f, 720.0f});
	clearFlashSprite_->SetColor({1.0f, 1.0f, 1.0f, 0.0f});

	// 粒子を生成
	uint32_t particleTexture = TextureManager::Load("white1x1.png");

	for (int i = 0; i < kClearParticleCount; i++) {

		clearParticles_[i].reset(Sprite::Create(particleTexture, {634.0f, 354.0f}));
		clearParticles_[i]->SetSize({kClearParticleSize, kClearParticleSize});
		clearParticles_[i]->SetColor({1.0f, 0.8f, 0.3f, 0.0f});

		float angle = (2.0f * std::numbers::pi_v<float> * i) / kClearParticleCount;
		float speed = 5.0f + (i % 4) * 1.5f;

		particleVelocityX_[i] = std::cos(angle) * speed;
		particleVelocityY_[i] = std::sin(angle) * speed;
	}
}

// CLEAR文字の拡大・縮小を計算
float ClearSceneEffect::CalculateTitleScale(float t) const {

	if (t < 0.8f) {
		float ease = t / 0.8f;
		return 0.1f + 5.4f * ease;
	}

	float ease = (t - 0.8f) / 0.2f;
	return 5.5f - 0.5f * ease;
}

float ClearSceneEffect::Update(float finalTitleScale) {

	float scale = finalTitleScale;

	// CLEAR文字の登場アニメーション
	if (clearTitleTimer_ < kClearTitleAnimationFrame) {

		clearTitleTimer_++;

		float t = static_cast<float>(clearTitleTimer_) / kClearTitleAnimationFrame;

		scale = CalculateTitleScale(t);
	}

	// CLEAR登場後に粒子を発生させる
	if (clearTitleTimer_ >= kClearTitleAnimationFrame) {
		clearParticlesStarted_ = true;
		clearFlashStarted_ = true;
	}

	// 粒子とフラッシュの更新
	UpdateClearParticles();
	UpdateClearFlash();

	return scale;
}

// 粒子の移動と消滅
void ClearSceneEffect::UpdateClearParticles() {

	if (clearParticlesStarted_ && clearParticleTimer_ < kClearParticleFrame) {

		clearParticleTimer_++;

		for (int i = 0; i < kClearParticleCount; i++) {

			float x = 640.0f + particleVelocityX_[i] * clearParticleTimer_;
			float y = 360.0f + particleVelocityY_[i] * clearParticleTimer_;

			clearParticles_[i]->SetPosition({x, y});

			float alpha = 1.0f - static_cast<float>(clearParticleTimer_) / kClearParticleFrame;
			float size = kClearParticleSize * alpha;

			clearParticles_[i]->SetSize({size, size});
			clearParticles_[i]->SetColor({1.0f, 0.8f, 0.3f, alpha});
		}
	}
}

// フラッシュ演出
void ClearSceneEffect::UpdateClearFlash() {

	if (clearFlashStarted_ && clearFlashTimer_ < kClearFlashFrame) {

		clearFlashTimer_++;

		float alpha = 0.0f;

		if (clearFlashTimer_ <= kClearFlashFadeFrame) {
			alpha = 1.0f - static_cast<float>(clearFlashTimer_) / kClearFlashFadeFrame;
		}

		clearFlashSprite_->SetColor({1.0f, 1.0f, 1.0f, alpha});
	}
}

void ClearSceneEffect::Draw() {

	clearFlashSprite_->Draw();

	if (clearParticlesStarted_) {
		for (int i = 0; i < kClearParticleCount; i++) {
			clearParticles_[i]->Draw();
		}
	}
}