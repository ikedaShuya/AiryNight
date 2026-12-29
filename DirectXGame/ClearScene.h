#pragma once

#include "ClearSceneEffect.h"
#include "ClearSceneLayout.h"
#include "ClearSceneState.h"
#include "KamataEngine.h"
#include "Math.h"
#include "Scene.h"
#include "SkyDome.h"

#include <memory>

class Effect;

class ClearScene : public Scene {
public:
	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize(int stageNumber, int playTimer, int defeatedEnemyCount, int remainingHp, int totalEnemyCount);

	/// <summary>
	/// 更新
	/// </summary>
	void OnUpdate() override;

	/// <summary>
	/// 描画
	/// </summary>
	void OnDraw() override;

	// シーン・リザルト情報取得
	bool IsFinished() const override { return finished_; }
	int GetScore() const { return score_; }
	char GetRank() const { return rank_; }
	const char* GetRankDescription() const { return rankDescription_; }

private:

	// リザルト表示桁数
	static constexpr int kTimeDigitCount = ClearSceneLayout::kTimeDigitCount;

	static constexpr int kDefeatedCountDigitCount = ClearSceneLayout::kDefeatedCountDigitCount;

	friend class ClearSceneEffectState;
	friend class ClearSceneResultState;

	// ============================
	// 内部処理
	// ============================

	// 状態変更
	void ChangeState(std::unique_ptr<ClearSceneState> newState);

	// レイアウト反映
	void UpdateLayout();

	// スプライト生成
	void InitializeSprites(const char* textureFileName);
	void InitializeTimeSprites(const char* digitTextureNames[10]);
	void InitializeDefeatedCountSprites(const char* digitTextureNames[10]);

	// 数字スプライトの共通生成
	void InitializeDigitSprites(std::unique_ptr<KamataEngine::Sprite>* sprites, const int* digits, int digitCount, const float (*positions)[2], const float* size, const char* digitTextureNames[10]);

	// 数字スプライトのレイアウト更新
	void UpdateDigitSpritesLayout(std::unique_ptr<KamataEngine::Sprite>* sprites, int digitCount, const float (*positions)[2], const float* size);

	// リザルト計算
	void CalculateScore();
	void DetermineRank();

	// 数字変換
	void CalculateTimeDigits();
	void CalculateDefeatedCountDigits();

	// ============================
	// メンバ変数
	// ============================

	// リザルト画面レイアウト
	ClearSceneLayout layout_;

	// シーン管理
	bool finished_ = false;
	int stageNumber_ = 1;

	// リザルト情報
	int playTimer_ = 0;
	int defeatedEnemyCount_ = 0;
	int remainingHp_ = 0;
	int totalEnemyCount_ = 0;
	int score_ = 0;
	char rank_ = 'C';
	const char* rankDescription_ = "Clear";

	// カメラ・背景
	KamataEngine::Camera camera_;
	KamataEngine::WorldTransform worldTransformTitle_;
	std::unique_ptr<KamataEngine::Model> modelTitle_;
	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<KamataEngine::Model> modelSkyDome_;

	// リザルト表示用スプライト
	std::unique_ptr<KamataEngine::Sprite> resultStageSprite_;
	std::unique_ptr<KamataEngine::Sprite> resultTimeSprite_;
	std::unique_ptr<KamataEngine::Sprite> resultDefeatedSprite_;
	std::unique_ptr<KamataEngine::Sprite> resultPanelSprite_;

	// ステージ番号表示
	std::unique_ptr<KamataEngine::Sprite> stageNumberSprite_;

	// プレイ時間表示
	std::unique_ptr<KamataEngine::Sprite> timeSprites_[kTimeDigitCount];
	std::unique_ptr<KamataEngine::Sprite> timeColonSprite_;
	std::unique_ptr<KamataEngine::Sprite> timeColonDot2Sprite_;
	int timeDigits_[kTimeDigitCount] = {};

	// 敵撃破数表示
	std::unique_ptr<KamataEngine::Sprite> defeatedCountSprites_[kDefeatedCountDigitCount];
	int defeatedCountDigits_[kDefeatedCountDigitCount] = {};

	// 操作案内
	std::unique_ptr<KamataEngine::Sprite> pressSpaceSprite_;

	// クリア演出
	ClearSceneEffect clearSceneEffect_;
	Effect* effect_ = nullptr;

	// シーン状態
	std::unique_ptr<ClearSceneState> state_;
	std::unique_ptr<ClearSceneState> nextState_;
};