#include "ClearScene.h"

using namespace KamataEngine;

// クリアタイムと獲得スコアの対応表
struct TimeScoreData {
	int timeLimit;
	int score;
};

constexpr TimeScoreData kTimeScoreTable[] = {
    {7200,  200},
    {10800, 150},
    {14400, 100},
};

// スコア配点データ
struct ScorePointData {
	int goalScore;
	int enemyMaxScore;
	int hpMaxScore;
	int hpMaxValue;
	int defaultTimeScore;
};

constexpr ScorePointData kScorePointData = {
    300, // ゴール到達
    250, // 敵撃破
    250, // 残りHP
    20,  // 最大HP
    50,  // 基本タイムスコア
};

// ランク判定データ
struct RankData {
	int scoreThreshold;
	char rank;
	const char* description;
};

// ランク判定テーブル
constexpr RankData kRankTable[] = {
    {900, 'S', "Excellent"},
    {750, 'A', "Great"    },
    {500, 'B', "Good"     },
    {0,   'C', "Clear"    },
};

// ステージ番号とカウントダウン画像の対応表
struct StageTextureData {
	int stageNumber;
	const char* textureFileName;
};

constexpr StageTextureData kStageTextureTable[] = {
    {1, "countdown_1.png"},
    {2, "countdown_2.png"},
    {3, "countdown_3.png"},
};

// ステージ番号に対応する画像名を取得
static const char* GetStageTextureFileName(int stageNumber) {

	for (const StageTextureData& data : kStageTextureTable) {
		if (data.stageNumber == stageNumber) {
			return data.textureFileName;
		}
	}

	return "countdown_0.png";
}

// スコアを0～最大値の範囲に制限
static int LimitScore(int score, int maxScore) {

	if (score < 0) {
		return 0;
	}

	if (score > maxScore) {
		return maxScore;
	}

	return score;
}

// 達成率に応じたスコアを計算
static int CalculateRateScore(int current, int maxValue, int maxScore) {

	if (maxValue <= 0) {
		return 0;
	}

	int score = current * maxScore / maxValue;

	return LimitScore(score, maxScore);
}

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

	// ステージ番号から画像を取得
	const char* textureFileName = GetStageTextureFileName(stageNumber_);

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

	// ゴール到達スコア
	const int goalScore = kScorePointData.goalScore;

	// 敵の撃破率によるスコア
	int enemyScore = kScorePointData.enemyMaxScore;

	if (totalEnemyCount_ > 0) {
		enemyScore = CalculateRateScore(defeatedEnemyCount_, totalEnemyCount_, kScorePointData.enemyMaxScore);
	}

	// 残りHPによるスコア
	int hpScore = CalculateRateScore(remainingHp_, kScorePointData.hpMaxValue, kScorePointData.hpMaxScore);

	// クリアタイムによるスコア
	int timeScore = kScorePointData.defaultTimeScore;

	for (const TimeScoreData& data : kTimeScoreTable) {

		if (playTimer_ <= data.timeLimit) {
			timeScore = data.score;
			break;
		}
	}

	// 合計スコア
	score_ = goalScore + enemyScore + hpScore + timeScore;
}

void ClearScene::DetermineRank() {

	// 初期ランク
	rank_ = 'C';
	rankDescription_ = "Clear";

	// スコアからランクを判定
	for (const RankData& data : kRankTable) {

		if (score_ >= data.scoreThreshold) {
			rank_ = data.rank;
			rankDescription_ = data.description;
			break;
		}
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

// スプライト配列を描画
template<typename T, size_t N> static void DrawSprites(const T (&sprites)[N]) {

	for (const auto& sprite : sprites) {
		sprite->Draw();
	}
}

void ClearScene::OnDraw() {

	Model::PreDraw();

	skyDome_->Draw();

	modelTitle_->Draw(worldTransformTitle_, camera_);

	Model::PostDraw();

	Sprite::PreDraw();

	// エフェクトの描画
	effect_->Draw();

	// リザルト画面の描画データ
	Sprite* resultSprites[] = {
	    resultPanelSprite_.get(), stageNumberSprite_.get(), resultStageSprite_.get(), resultTimeSprite_.get(), resultDefeatedSprite_.get(), pressSpaceSprite_.get(),
	};

	// リザルト画面の描画
	DrawSprites(resultSprites);

	// プレイ時間の数字を描画
	DrawSprites(timeSprites_);

	// 敵の撃破数を描画
	DrawSprites(defeatedCountSprites_);

	// コロンの描画データ
	Sprite* colonSprites[] = {
	    timeColonSprite_.get(),
	    timeColonDot2Sprite_.get(),
	};

	DrawSprites(colonSprites);

	Sprite::PostDraw();
}