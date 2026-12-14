#include "HpBar.h"

using namespace KamataEngine;

void HpBar::Initialize() {
	// テクスチャ読み込み
	backgroundTexture_ = TextureManager::Load("hp_bar_bg.png");
	foregroundTexture_ = TextureManager::Load("hp_bar_fg.png");

	// スプライト生成
	background_.reset(Sprite::Create(backgroundTexture_, position_));
	foreground_.reset(Sprite::Create(foregroundTexture_, position_));

	// 左上基準に設定
	background_->SetAnchorPoint({0.0f, 0.0f});
	foreground_->SetAnchorPoint({0.0f, 0.0f});

	// サイズ設定
	background_->SetSize(size_);
	foreground_->SetSize(size_);
}

void HpBar::Update(int hp, int maxHp) {
	if (maxHp <= 0) {
		return;
	}

	float hpRate = static_cast<float>(hp) / static_cast<float>(maxHp);

	if (hpRate < 0.0f) {
		hpRate = 0.0f;
	} else if (hpRate > 1.0f) {
		hpRate = 1.0f;
	}

	foreground_->SetSize({size_.x * hpRate, size_.y});
}

void HpBar::Draw() {
	background_->Draw();
	foreground_->Draw();
}

void HpBar::OnHpChanged(int hp, int maxHp) { Update(hp, maxHp); }

void HpBar::SetPosition(const Vector2& value) {
	position_ = value;

	background_->SetPosition(position_);
	foreground_->SetPosition(position_);
}

void HpBar::SetSize(const Vector2& value) {
	size_ = value;

	background_->SetSize(size_);
	Update(20, 20);
}

void HpBar::ResetParameters() {
	SetPosition({90.0f, 20.0f});
	SetSize({100.0f, 10.0f});
}