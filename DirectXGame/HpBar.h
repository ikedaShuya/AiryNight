#pragma once

#include "KamataEngine.h"
#include "PlayerHpObserver.h"
#include <memory>

class HpBar : public PlayerHpObserver {
public:
	// 初期化
	void Initialize();

	// HPに応じて更新
	void Update(int hp, int maxHp);

	// 描画
	void Draw();

	// HP変更通知を受け取る
	void OnHpChanged(int hp, int maxHp) override;

	// パラメータ取得・変更
	KamataEngine::Vector2 GetPosition() const { return position_; }
	KamataEngine::Vector2 GetSize() const { return size_; }

	void SetPosition(const KamataEngine::Vector2& value);
	void SetSize(const KamataEngine::Vector2& value);

	void ResetParameters();

private:
	// HPバーの背景と前景
	std::unique_ptr<KamataEngine::Sprite> background_;
	std::unique_ptr<KamataEngine::Sprite> foreground_;

	// テクスチャ
	uint32_t backgroundTexture_ = 0;
	uint32_t foregroundTexture_ = 0;

	// HPバーの表示設定
	KamataEngine::Vector2 position_ = {90.0f, 20.0f};
	KamataEngine::Vector2 size_ = {100.0f, 10.0f};
};