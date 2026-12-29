#pragma once

#include "Effect.h"
#include "GameStartEffectState.h"
#include "KamataEngine.h"
#include <memory>

class GameStartEffect : public Effect {
public:
	// 初期化
	void Initialize() override;

	// 更新
	void Update();

	// 描画
	void Draw() override;

	// 演出が終了したか
	bool IsFinished() const { return timer_ >= stagePreviewFrame_ + countdownFrame_ + goFrame_; }

	// 演出中の表示番号
	int GetCountdownNumber() const { return countdownNumber_; }

	// 経過時間
	int GetTimer() const { return timer_; }

	// 演出時間の取得
	int GetStagePreviewFrame() const { return stagePreviewFrame_; }
	int GetCountdownFrame() const { return countdownFrame_; }
	int GetGoFrame() const { return goFrame_; }

	// 演出時間の変更
	void SetStagePreviewFrame(int value) { stagePreviewFrame_ = value; }
	void SetCountdownFrame(int value) { countdownFrame_ = value; }
	void SetGoFrame(int value) { goFrame_ = value; }

	// パラメータ初期化
	void ResetParameters();

	// ゲーム開始演出を最初から再生する
	void Restart();

private:
	friend class GameStartStagePreviewState;
	friend class GameStartCountdownState;
	friend class GameStartGoState;

	void ChangeState(std::unique_ptr<GameStartEffectState> newState);

	// カウントダウン状態を初期化
	void ResetCountdownState();

	std::unique_ptr<GameStartEffectState> state_;
	std::unique_ptr<GameStartEffectState> nextState_;

	// 演出タイマー
	int timer_ = 0;

	// 演出時間
	int stagePreviewFrame_ = 60;
	int countdownFrame_ = 180;
	int goFrame_ = 30;
		
	// カウントダウン表示番号
	int countdownNumber_ = 0;

	// カウントダウン画像
	std::unique_ptr<KamataEngine::Sprite> countdown3Sprite_;
	std::unique_ptr<KamataEngine::Sprite> countdown2Sprite_;
	std::unique_ptr<KamataEngine::Sprite> countdown1Sprite_;
	std::unique_ptr<KamataEngine::Sprite> countdownGoSprite_;
};