#pragma once
#include "KamataEngine.h"
#include "Effect.h"
#include <memory>

class ClearSceneEffect : public Effect {
public:
	void Initialize() override;

	float Update(float finalTitleScale);

	void Draw() override;

	bool IsFlashFinished() const { return clearFlashTimer_ >= kClearFlashFrame; }

private:

	// CLEAR文字の拡大・縮小を計算
	float CalculateTitleScale(float t) const;

	void UpdateClearParticles();
	void UpdateClearFlash();

	// CLEAR文字の登場演出
	int clearTitleTimer_ = 0;
	static constexpr int kClearTitleAnimationFrame = 30;

	// フラッシュ演出
	static constexpr int kClearFlashFrame = 90;
	static constexpr int kClearFlashFadeFrame = 15;

	std::unique_ptr<KamataEngine::Sprite> clearFlashSprite_;
	int clearFlashTimer_ = 0;
	bool clearFlashStarted_ = false;

	// 粒子演出
	static constexpr int kClearParticleCount = 32;

	static constexpr int kClearParticleFrame = 60;
	static constexpr float kClearParticleSize = 24.0f;

	std::unique_ptr<KamataEngine::Sprite> clearParticles_[kClearParticleCount];
	float particleVelocityX_[kClearParticleCount] = {};
	float particleVelocityY_[kClearParticleCount] = {};

	int clearParticleTimer_ = 0;
	bool clearParticlesStarted_ = false;
};