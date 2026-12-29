#pragma once

#include "Effect.h"
#include "KamataEngine.h"

#include <memory>

class GameClearEffect : public Effect {
public:
	// 初期化
	void Initialize() override;

	// 演出開始
	void Start();

	// 更新
	bool Update();

	// 描画
	void Draw() override;

	// 演出中かどうか
	bool IsPlaying() const { return isPlaying_; }

	// 終了
	~GameClearEffect() override;

	// クリア演出をリセットする
	void Reset();

	// 演出時間・フラッシュ設定
	int GetGameClearFrame() const { return gameClearFrame_; }
	int GetFlashFrame() const { return flashFrame_; }
	float GetFlashAlpha() const { return flashAlpha_; }

	void SetGameClearFrame(int value) { gameClearFrame_ = value; }
	void SetFlashFrame(int value) { flashFrame_ = value; }
	void SetFlashAlpha(float value) { flashAlpha_ = value; }

	void ResetParameters();

private:
	// 演出中かどうか
	bool isPlaying_ = false;

	// 演出タイマー
	int timer_ = 0;

	// 演出時間
	int gameClearFrame_ = 120;

	// フラッシュ時間
	int flashFrame_ = 10;

	// フラッシュの強さ
	float flashAlpha_ = 1.0f;

	// フラッシュ用スプライト
	std::unique_ptr<KamataEngine::Sprite> flashSprite_;
};