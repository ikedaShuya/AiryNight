#pragma once

#include "KamataEngine.h"
#include "Effect.h"
#include "GameOverEffectState.h"
#include <memory>

class GameOverEffect : public Effect {
public:
	// 初期化
	void Initialize() override;

	// ゲームオーバー演出開始
	void Start(const KamataEngine::Camera& camera);

	// 更新
	bool Update(KamataEngine::Camera& camera);

	// 描画
	void Draw() override;

	// 演出中かどうか
	bool IsPlaying() const { return isPlaying_; }

	// ゲームオーバー演出をリセットする
	void Reset(KamataEngine::Camera& camera);

	// 演出パラメータ取得・変更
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

	std::unique_ptr<GameOverEffectState> state_;
	std::unique_ptr<GameOverEffectState> nextState_;

	// 演出中かどうか
	bool isPlaying_ = false;

	// 演出タイマー
	int timer_ = 0;

	// 演出時間
	int gameOverFrame_ = 90;

	// 赤いフラッシュの強さ
	float flashAlpha_ = 0.55f;

	// カメラズーム量
	float zoomAmount_ = 0.35f;

	// 赤い衝撃演出の時間
	int flashFrame_ = 10;

	// カメラズームの時間
	int zoomFrame_ = 30;

	// 開始時のカメラ画角
	float startFovY_ = 0.0f;

	// 暗転用スプライト
	std::unique_ptr<KamataEngine::Sprite> fadeSprite_;
};