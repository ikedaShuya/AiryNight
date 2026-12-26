#include "ClearScene.h"

using namespace KamataEngine;

void ClearScene::UpdateLayout() {

	// 単体スプライトのレイアウト反映
	struct SpriteLayoutData {
		Sprite* sprite;
		const float* position;
		const float* size;
	};

	const SpriteLayoutData spriteLayouts[] = {
	    {resultStageSprite_.get(),    layout_.GetResultStagePosition(),    layout_.GetResultStageSize()   },
	    {stageNumberSprite_.get(),    layout_.GetStageNumberPosition(),    layout_.GetStageNumberSize()   },
	    {resultTimeSprite_.get(),     layout_.GetResultTimePosition(),     layout_.GetResultTimeSize()    },
	    {resultPanelSprite_.get(),    layout_.GetPanelPosition(),          layout_.GetPanelSize()         },
	    {timeColonSprite_.get(),      layout_.GetColonPosition(),          layout_.GetColonSize()         },
	    {timeColonDot2Sprite_.get(),  layout_.GetColonPosition2(),         layout_.GetColonSize()         },
	    {resultDefeatedSprite_.get(), layout_.GetResultDefeatedPosition(), layout_.GetResultDefeatedSize()},
	    {pressSpaceSprite_.get(),     layout_.GetPressSpacePosition(),     layout_.GetPressSpaceSize()    },
	};

	for (const auto& data : spriteLayouts) {
		data.sprite->SetPosition({data.position[0], data.position[1]});
		data.sprite->SetSize({data.size[0], data.size[1]});
	}

	// プレイ時間の数字
	const auto& timePosition = layout_.GetTimePosition();
	const auto& timeSize = layout_.GetTimeSize();

	for (int i = 0; i < kTimeDigitCount; i++) {
		timeSprites_[i]->SetPosition({timePosition[i][0], timePosition[i][1]});
		timeSprites_[i]->SetSize({timeSize[0], timeSize[1]});
	}

	// 撃破数の数字
	const auto& defeatedPosition = layout_.GetDefeatedPosition();
	const auto& defeatedSize = layout_.GetDefeatedSize();

	for (int i = 0; i < kDefeatedCountDigitCount; i++) {
		defeatedCountSprites_[i]->SetPosition({defeatedPosition[i][0], defeatedPosition[i][1]});
		defeatedCountSprites_[i]->SetSize({defeatedSize[0], defeatedSize[1]});
	}
}

void ClearScene::InitializeSprites(const char* textureFileName) {

	// リザルト画面の単体スプライト生成データ
	struct SpriteInitData {
		std::unique_ptr<Sprite>* sprite;
		const char* textureName;
	};

	const SpriteInitData spriteInitDatas[] = {
	    {&resultPanelSprite_,    "white1x1.png"       },
        {&resultStageSprite_,    "result_stage.png"   },
        {&resultTimeSprite_,     "result_time.png"    },
        {&resultDefeatedSprite_, "result_defeated.png"},
	    {&pressSpaceSprite_,     "pressSpace.png"     },
        {&stageNumberSprite_,    textureFileName      },
        {&timeColonSprite_,      "white1x1.png"       },
        {&timeColonDot2Sprite_,  "white1x1.png"       },
	};

	for (const auto& data : spriteInitDatas) {
		data.sprite->reset(Sprite::Create(TextureManager::Load(data.textureName), {0.0f, 0.0f}));
	}

	// リザルト情報の背景パネルの色
	resultPanelSprite_->SetColor({0.03f, 0.06f, 0.12f, 0.90f});

	// PRESS SPACEを初期状態では非表示にする
	pressSpaceSprite_->SetColor({1.0f, 1.0f, 1.0f, 0.0f});

	// 数字用テクスチャ
	const char* digitTextureNames[10] = {
	    "countdown_0.png", "countdown_1.png", "countdown_2.png", "countdown_3.png", "countdown_4.png", "countdown_5.png", "countdown_6.png", "countdown_7.png", "countdown_8.png", "countdown_9.png",
	};

	InitializeTimeSprites(digitTextureNames);
	InitializeDefeatedCountSprites(digitTextureNames);

	// レイアウト設定を反映
	UpdateLayout();
}

void ClearScene::CalculateTimeDigits() {

	// プレイ時間を分と秒に変換
	int totalSeconds = playTimer_ / 60;
	int minutes = totalSeconds / 60;
	int seconds = totalSeconds % 60;

	// 99分を超えた場合は99分にする
	if (minutes > 99) {
		minutes = 99;
	}

	// 4桁の数字に分解
	timeDigits_[0] = minutes / 10;
	timeDigits_[1] = minutes % 10;
	timeDigits_[2] = seconds / 10;
	timeDigits_[3] = seconds % 10;
}

void ClearScene::CalculateDefeatedCountDigits() {

	// 敵の撃破数を2桁に制限
	int defeatedCount = defeatedEnemyCount_;

	if (defeatedCount > 99) {
		defeatedCount = 99;
	}

	// 2桁の数字に分解
	defeatedCountDigits_[0] = defeatedCount / 10;
	defeatedCountDigits_[1] = defeatedCount % 10;
}

void ClearScene::InitializeTimeSprites(const char* digitTextureNames[10]) {

	CalculateTimeDigits();

	const auto& position = layout_.GetTimePosition();
	const auto& size = layout_.GetTimeSize();

	for (int i = 0; i < kTimeDigitCount; i++) {
		timeSprites_[i].reset(Sprite::Create(TextureManager::Load(digitTextureNames[timeDigits_[i]]), {position[i][0], position[i][1]}));

		timeSprites_[i]->SetSize({size[0], size[1]});
	}
}

void ClearScene::InitializeDefeatedCountSprites(const char* digitTextureNames[10]) {

	CalculateDefeatedCountDigits();

	const auto& position = layout_.GetDefeatedPosition();
	const auto& size = layout_.GetDefeatedSize();

	for (int i = 0; i < kDefeatedCountDigitCount; i++) {
		defeatedCountSprites_[i].reset(Sprite::Create(TextureManager::Load(digitTextureNames[defeatedCountDigits_[i]]), {position[i][0], position[i][1]}));

		defeatedCountSprites_[i]->SetSize({size[0], size[1]});
	}
}