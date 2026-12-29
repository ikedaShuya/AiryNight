#pragma once
#include "KamataEngine.h"
#include <cstdint>

// 前方宣言
class Player;

/// <summary>
/// カメラコントローラ
/// </summary>
class CameraController {
public:
	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize(KamataEngine::Camera* camera);

	/// <summary>
	/// 更新
	/// </summary>
	void Update();

	void SetTarget(Player* target) { target_ = target; }

	void Reset();

	// カメラパラメータ取得
	const KamataEngine::Vector3& GetTargetOffset() const { return targetOffset_; }
	float GetInterpolationRate() const { return interpolationRate_; }
	float GetVelocityBias() const { return velocityBias_; }

	// カメラパラメータ変更
	void SetTargetOffset(const KamataEngine::Vector3& value) { targetOffset_ = value; }
	void SetInterpolationRate(float value) { interpolationRate_ = value; }
	void SetVelocityBias(float value) { velocityBias_ = value; }

	// 矩形
	struct Rect {
		float left = 0.0f;   // 左端
		float right = 1.0f;  // 右端
		float bottom = 0.0f; // 下端
		float top = 1.0f;    // 上端
	};

	void SetMovableArea(const Rect& area) { movableArea_ = area; }
	void SetMovableAreaByMapSize(uint32_t mapWidth, uint32_t mapHeight);

	// カメラ移動範囲取得
	const Rect& GetMovableArea() const { return movableArea_; }

	// プレイヤーの画面内移動許容範囲取得
	static const Rect& GetTargetMargin() { return targetMargin; }

	// 全パラメータ初期化
	void ResetParameters();

	// カメラシェイク
	void StartShake(float power, int duration);

private:
	// カメラ（スライド6）
	KamataEngine::Camera* camera_ = nullptr;

	Player* target_ = nullptr;

	// 追従対象とカメラの座標の差（オフセット）
	KamataEngine::Vector3 targetOffset_ = {0, 0, -15.0f};

	// カメラ移動範囲
	Rect movableArea_ = {0, 100, 0, 20};

	// カメラの目標座標
	KamataEngine::Vector3 destination_ = {0.0f, 0.0f, 0.0f};

	float interpolationRate_ = 0.1f;
	float velocityBias_ = 5.0f;

	// 追従対象の各方向へのカメラ移動範囲
	static inline const Rect targetMargin = {-12.0f, 12.0f, -3.0f, 6.0f};

	// カメラシェイク
	int shakeTimer_ = 0;
	float shakePower_ = 0.0f;
	KamataEngine::Vector3 shakeOffset_ = {};
};