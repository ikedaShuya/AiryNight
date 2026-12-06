#pragma once
#include "KamataEngine.h"

class Goal {
public:
	void Initialize(const KamataEngine::Vector3& position);
	void SetPosition(const KamataEngine::Vector3& position);
	void Draw(KamataEngine::Model* model, const KamataEngine::Camera& camera);

	const KamataEngine::Vector3& GetPosition() const { return position_; }

	// プレイヤーがゴール範囲内にいるか
	bool IsPlayerInGoalRange(const KamataEngine::Vector3& playerPosition) const;

	// パラメータ取得
	float GetPoleWidth() const { return poleWidth_; }
	float GetPoleHeight() const { return poleHeight_; }
	float GetPoleDepth() const { return poleDepth_; }

	float GetFlagWidth() const { return flagWidth_; }
	float GetFlagHeight() const { return flagHeight_; }
	float GetFlagDepth() const { return flagDepth_; }

	float GetRangeWidth() const { return rangeWidth_; }
	float GetRangeUp() const { return rangeUp_; }
	float GetRangeDown() const { return rangeDown_; }

	// パラメータ変更
	void SetPoleWidth(float value);
	void SetPoleHeight(float value);
	void SetPoleDepth(float value);

	void SetFlagWidth(float value);
	void SetFlagHeight(float value);
	void SetFlagDepth(float value);

	void SetRangeWidth(float value) { rangeWidth_ = value; }
	void SetRangeUp(float value) { rangeUp_ = value; }
	void SetRangeDown(float value) { rangeDown_ = value; }

	// 位置調整
	float GetPoleOffsetY() const { return poleOffsetY_; }
	float GetFlagOffsetX() const { return flagOffsetX_; }
	float GetFlagOffsetY() const { return flagOffsetY_; }

	void SetPoleOffsetY(float value);
	void SetFlagOffsetX(float value);
	void SetFlagOffsetY(float value);

	// 全パラメータ初期化
	void ResetParameters();

private:
	KamataEngine::WorldTransform worldTransformPole_;
	KamataEngine::WorldTransform worldTransformFlag_;
	KamataEngine::Vector3 position_;

	// ポールのサイズ
	float poleWidth_ = 0.15f;
	float poleHeight_ = 4.0f;
	float poleDepth_ = 0.15f;

	// 旗のサイズ
	float flagWidth_ = 0.8f;
	float flagHeight_ = 0.5f;
	float flagDepth_ = 0.1f;

	// ゴール判定範囲
	float rangeWidth_ = 1.0f;
	float rangeUp_ = 3.0f;
	float rangeDown_ = 1.0f;

	// 位置
	float poleOffsetY_ = 1.0f;
	float flagOffsetX_ = 0.4f;
	float flagOffsetY_ = 2.8f;
};