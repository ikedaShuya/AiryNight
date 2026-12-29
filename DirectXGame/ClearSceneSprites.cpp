#include "ClearScene.h"

using namespace KamataEngine;

// 数値を2桁に分解
static void ConvertToTwoDigits(int value, int& tens, int& ones) {
	tens = value / 10;
	ones = value % 10;
}

// 数字スプライトのレイアウト更新
void ClearScene::UpdateDigitSpritesLayout(std::unique_ptr<Sprite>* sprites, int digitCount, const float (*positions)[2], const float* size) {
	for (int i = 0; i < digitCount; i++) {
		sprites[i]->SetPosition({positions[i][0], positions[i][1]});
		sprites[i]->SetSize({size[0], size[1]});
	}
}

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
	UpdateDigitSpritesLayout(timeSprites_, kTimeDigitCount, layout_.GetTimePosition(), layout_.GetTimeSize());

	// 撃破数の数字
	UpdateDigitSpritesLayout(defeatedCountSprites_, kDefeatedCountDigitCount, layout_.GetDefeatedPosition(), layout_.GetDefeatedSize());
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

	// 分と秒をそれぞれ2桁に分解
	ConvertToTwoDigits(minutes, timeDigits_[0], timeDigits_[1]);
	ConvertToTwoDigits(seconds, timeDigits_[2], timeDigits_[3]);
}

void ClearScene::CalculateDefeatedCountDigits() {

	// 敵の撃破数を2桁に制限
	int defeatedCount = defeatedEnemyCount_;

	if (defeatedCount > 99) {
		defeatedCount = 99;
	}

	// 2桁に分解
	ConvertToTwoDigits(defeatedCount, defeatedCountDigits_[0], defeatedCountDigits_[1]);
}

// 数字スプライトの共通生成
void ClearScene::InitializeDigitSprites(std::unique_ptr<Sprite>* sprites, const int* digits, int digitCount, const float (*positions)[2], const float* size, const char* digitTextureNames[10]) {
	for (int i = 0; i < digitCount; i++) {
		sprites[i].reset(Sprite::Create(TextureManager::Load(digitTextureNames[digits[i]]), {positions[i][0], positions[i][1]}));

		sprites[i]->SetSize({size[0], size[1]});
	}
}

void ClearScene::InitializeTimeSprites(const char* digitTextureNames[10]) {

	CalculateTimeDigits();

	InitializeDigitSprites(timeSprites_, timeDigits_, kTimeDigitCount, layout_.GetTimePosition(), layout_.GetTimeSize(), digitTextureNames);
}

void ClearScene::InitializeDefeatedCountSprites(const char* digitTextureNames[10]) {

	CalculateDefeatedCountDigits();

	InitializeDigitSprites(defeatedCountSprites_, defeatedCountDigits_, kDefeatedCountDigitCount, layout_.GetDefeatedPosition(), layout_.GetDefeatedSize(), digitTextureNames);
}