#include "ClearScene.h"

using namespace KamataEngine;

// クリア演出状態
void ClearSceneEffectState::Update(ClearScene& clearScene) {

	// クリア演出を更新
	float clearTitleScale = clearScene.clearSceneEffect_.Update(clearScene.layout_.GetClearTitleScale());

	clearScene.worldTransformTitle_.scale_ = {clearTitleScale, clearTitleScale, clearTitleScale};

	// フラッシュ演出が終わったらリザルト待機状態へ
	if (clearScene.clearSceneEffect_.IsFlashFinished()) {
		clearScene.pressSpaceSprite_->SetColor({1.0f, 1.0f, 1.0f, 1.0f});
		clearScene.ChangeState(std::make_unique<ClearSceneResultState>());
	}
}

// リザルト待機状態
void ClearSceneResultState::Update(ClearScene& clearScene) {

	// Spaceキーで次のシーンへ
	if (Input::GetInstance()->PushKey(DIK_SPACE)) {
		clearScene.finished_ = true;
	}
}

// 状態変更
void ClearScene::ChangeState(std::unique_ptr<ClearSceneState> newState) { nextState_ = std::move(newState); }

void ClearScene::Initialize(int stageNumber, int playTimer, int defeatedEnemyCount, int remainingHp, int totalEnemyCount) {

	stageNumber_ = stageNumber;

	remainingHp_ = remainingHp;
	playTimer_ = playTimer;

	totalEnemyCount_ = totalEnemyCount;
	defeatedEnemyCount_ = defeatedEnemyCount;

	modelTitle_.reset(Model::CreateFromOBJ("clear", true));

	camera_.Initialize();

	worldTransformTitle_.Initialize();

	worldTransformTitle_.translation_.y = 5.0f;

	// 最初は小さいサイズにする
	worldTransformTitle_.scale_ = {0.1f, 0.1f, 0.1f};

	modelSkyDome_.reset(Model::CreateFromOBJ("sky", true));
	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize(modelSkyDome_.get(), &camera_);

	// ステージ番号に対応した画像を選択
	const char* textureFileName = "countdown_0.png";

	switch (stageNumber_) {
	case 1:
		textureFileName = "countdown_1.png";
		break;
	case 2:
		textureFileName = "countdown_2.png";
		break;
	case 3:
		textureFileName = "countdown_3.png";
		break;
	}

	// エフェクトを基底クラスのポインタに登録
	effect_ = &clearSceneEffect_;

	// エフェクトの初期化
	effect_->Initialize();

	// クリア演出状態にする
	state_ = std::make_unique<ClearSceneEffectState>();

	InitializeSprites(textureFileName);

	layout_.Load();

	CalculateScore();
	DetermineRank();
}

void ClearScene::CalculateScore() {

	int goalScore = 300;
	int enemyScore = 0;
	int hpScore = 0;
	int timeScore = 0;

	// 敵の撃破率（最大250点）
	if (totalEnemyCount_ > 0) {
		enemyScore = defeatedEnemyCount_ * 250 / totalEnemyCount_;
	} else {
		enemyScore = 250;
	}

	if (enemyScore > 250) {
		enemyScore = 250;
	}

	// 残りHP（最大250点）
	hpScore = remainingHp_ * 250 / 20;

	if (hpScore < 0) {
		hpScore = 0;
	}

	if (hpScore > 250) {
		hpScore = 250;
	}

	// クリアタイム（最大200点）
	if (playTimer_ <= 7200) {
		timeScore = 200;
	} else if (playTimer_ <= 10800) {
		timeScore = 150;
	} else if (playTimer_ <= 14400) {
		timeScore = 100;
	} else {
		timeScore = 50;
	}

	// 合計スコア
	score_ = goalScore + enemyScore + hpScore + timeScore;
}

void ClearScene::DetermineRank() {

	if (score_ >= 900) {
		rank_ = 'S';
	} else if (score_ >= 750) {
		rank_ = 'A';
	} else if (score_ >= 500) {
		rank_ = 'B';
	} else {
		rank_ = 'C';
	}
}

void ClearScene::OnUpdate() {

	skyDome_->Update();

	layout_.EditWithImGui();

	UpdateLayout();

	// 現在の状態を更新
	if (state_) {
		state_->Update(*this);
	}

	// 状態を切り替える
	if (nextState_) {
		state_ = std::move(nextState_);
	}

	WorldTransformUpdate(worldTransformTitle_);
}

void ClearScene::OnDraw() {

	Model::PreDraw();

	skyDome_->Draw();

	modelTitle_->Draw(worldTransformTitle_, camera_);

	Model::PostDraw();

	Sprite::PreDraw();

	// エフェクトの描画
	effect_->Draw();

	resultPanelSprite_->Draw();

	stageNumberSprite_->Draw();

	// リザルト項目名を描画
	resultStageSprite_->Draw();
	resultTimeSprite_->Draw();
	resultDefeatedSprite_->Draw();
	pressSpaceSprite_->Draw();

	// プレイ時間の数字を描画
	for (int i = 0; i < 4; i++) {
		timeSprites_[i]->Draw();
	}

	// 敵の撃破数を描画
	for (int i = 0; i < 2; i++) {
		defeatedCountSprites_[i]->Draw();
	}

	// コロンを描画
	timeColonSprite_->Draw();
	timeColonDot2Sprite_->Draw();

	Sprite::PostDraw();
}