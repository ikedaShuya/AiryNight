#include "GameOverScene.h"
#include <cmath>

using namespace KamataEngine;

void GameOverScene::Initialize() {
	modelTitle_.reset(Model::CreateFromOBJ("gameOver", true));

	camera_.Initialize();

	worldTransformTitle_.Initialize();
	worldTransformTitle_.scale_ = {5.0f, 5.0f, 5.0f};

	modelSkyDome_.reset(Model::CreateFromOBJ("sky", true));
	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize(modelSkyDome_.get(), &camera_);

	// スプライト生成の共通処理
	auto createSprite = [](std::unique_ptr<Sprite>& sprite, const char* textureName, const Vector2& position) {
		sprite.reset(Sprite::Create(TextureManager::Load(textureName), position));
		sprite->SetAnchorPoint({0.5f, 0.5f});
	};

	createSprite(retrySprite_, "gameover_retry.png", {640.0f, 570.0f});
	createSprite(hintSprite_, "gameover_hint.png", {640.0f, 490.0f});
}

void GameOverScene::OnUpdate() {
	if (Input::GetInstance()->PushKey(DIK_SPACE)) {

		finished_ = true;
	}

	skyDome_->Update();

	// ゲームオーバータイトルをゆっくり脈動させる
	titleAnimationTimer_ += 1.0f / 60.0f;

	float scale = 5.0f + std::sin(titleAnimationTimer_ * 2.0f) * 0.15f;

	worldTransformTitle_.scale_ = {scale, scale, scale};

	WorldTransformUpdate(worldTransformTitle_);
}

void GameOverScene::OnDraw() {

	Model::PreDraw();

	modelTitle_->Draw(worldTransformTitle_, camera_);

	skyDome_->Draw();

	Model::PostDraw();

	 Sprite::PreDraw();

	//hintSprite_->Draw();
	retrySprite_->Draw();

	Sprite::PostDraw();
}