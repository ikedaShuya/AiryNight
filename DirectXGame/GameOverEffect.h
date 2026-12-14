#pragma once

#include "Effect.h"
#include "GameOverEffectState.h"
#include "KamataEngine.h"

#include <memory>

class GameOverEffect : public Effect {
public:
	void Initialize() override;
	void Start(const KamataEngine::Camera& camera);
	bool Update(KamataEngine::Camera& camera);
	void Draw() override;

	bool IsPlaying() const { return isPlaying_; }

	void Reset(KamataEngine::Camera& camera);

	int GetGameOverFrame() const { return gameOverFrame_; }
	int GetFlashFrame() const { return flashFrame_; }
	int GetZoomFrame() const { return zoomFrame_; }
	float GetFlashAlpha() const { return flashAlpha_; }
	float GetZoomAmount() const { return zoomAmount_; }

	void SetGameOverFrame(int value) { gameOverFrame_ = value; }
	void SetFlashFrame(int value) { flashFrame_ = value; }
	void SetZoomFrame(int value) { zoomFrame_ = value; }
	void SetFlashAlpha(float value) { flashAlpha_ = value; }
	void SetZoomAmount(float value) { zoomAmount_ = value; }

	void ResetParameters();

private:
	friend class GameOverEffectFlashState;
	friend class GameOverEffectFadeState;

	void ChangeState(std::unique_ptr<GameOverEffectState> newState);

	// 演出状態
	std::unique_ptr<GameOverEffectState> state_;
	std::unique_ptr<GameOverEffectState> nextState_;

	// 演出進行
	bool isPlaying_ = false;
	int timer_ = 0;

	// 演出時間
	int gameOverFrame_ = 90;
	int flashFrame_ = 10;
	int zoomFrame_ = 30;

	// 演出強度
	float flashAlpha_ = 0.55f;
	float zoomAmount_ = 0.35f;

	// カメラ
	float startFovY_ = 0.0f;

	// 暗転用スプライト
	std::unique_ptr<KamataEngine::Sprite> fadeSprite_;
};