#pragma once

#include "KamataEngine.h"
#include "Scene.h"
#include "SkyDome.h"
#include "TitleSceneState.h"

#include <memory>

/// <summary>
/// タイトルシーン
/// </summary>
class TitleScene : public Scene {
public:
	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize();

	/// <summary>
	/// 更新
	/// </summary>
	void OnUpdate() override;

	/// <summary>
	/// 描画
	/// </summary>
	void OnDraw() override;

	// デスフラグのgetter
	bool IsFinished() const override { return finished_; }

private:
	friend class TitleSceneIdleState;
	friend class TitleSceneStartingState;

	// 状態変更
	void ChangeState(std::unique_ptr<TitleSceneState> newState);

	// 終了状態
	bool finished_ = false;

	// カメラ・ワールド変換
	KamataEngine::Camera camera_;
	KamataEngine::WorldTransform worldTransformTitle_;

	// タイトル演出の進行
	float skyRotation_ = 0.0f;
	float pressSpaceTimer_ = 0.0f;
	float titleTimer_ = 0.0f;
	float cameraTimer_ = 0.0f;
	float startTimer_ = 0.0f;
	bool isStarting_ = false;

	// 3Dモデル・背景
	std::unique_ptr<KamataEngine::Model> modelTitle_;
	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<KamataEngine::Model> modelSkyDome_;

	// UI
	std::unique_ptr<KamataEngine::Sprite> pressSpaceSprite_;

	// シーン状態
	std::unique_ptr<TitleSceneState> state_;
	std::unique_ptr<TitleSceneState> nextState_;
};