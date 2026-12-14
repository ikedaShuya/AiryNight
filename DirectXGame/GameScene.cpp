#include "GameScene.h"
#include "Effect.h"
#include "MapChipField.h"
#include "SkyDome.h"

#include "Math.h"

#include <string>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace KamataEngine;

// ゲーム開始演出中
void GameSceneStartState::Update(GameScene& gameScene) { gameScene.UpdateStartState(); }

// ゲームプレイ中
void GameScenePlayingState::Update(GameScene& gameScene) { gameScene.UpdatePlayingState(); }

// ゲームオーバー演出中
void GameSceneGameOverState::Update(GameScene& gameScene) { gameScene.UpdateGameOverState(); }

// ゲームクリア演出中
void GameSceneClearState::Update(GameScene& gameScene) { gameScene.UpdateClearState(); }

// ゲーム開始演出中の処理
void GameScene::UpdateStartState() {

	gameStartEffect_.Update();

	skyDome_->Update();

	UpdateDefeatedEnemyCount();

	UpdateGameObjects();

	// 演出が終わったら操作を許可してプレイ状態へ
	if (gameStartEffect_.IsFinished()) {
		player_->SetControllable(true);
		playTimer_++;
		ChangeState(std::make_unique<GameScenePlayingState>());
	}
}

// ゲームプレイ中の処理
void GameScene::UpdatePlayingState() {

	// ゲーム終了判定
	if (CheckGameEnd()) {
		return;
	}

	playTimer_++;

	skyDome_->Update();

	UpdateDefeatedEnemyCount();

	// 門の状態を更新
	UpdateGate();

	UpdateGameObjects();

	enemyManager_.Update(player_.get());

	// 当たり判定と衝突演出
	HandleCollisions();
}

// カメラ・ブロック・プレイヤーを更新
void GameScene::UpdateGameObjects() {
	CController_->Update();
	blockManager_.Update();
	player_->Update();
}

// ゲーム終了判定
bool GameScene::CheckGameEnd() {

	// プレイヤー死亡判定
	if (player_->GetHp() <= 0) {
		gameOverEffect_.Start(camera_);
		player_->SetControllable(false);
		ChangeState(std::make_unique<GameSceneGameOverState>());
		return true;
	}

	// ゴール判定
	Vector3 playerPosition = player_->GetWorldPosition();

	if (goal_.IsPlayerInGoalRange(playerPosition) && gateOpened_) {
		gameClearEffect_.Start();
		player_->SetControllable(false);
		ChangeState(std::make_unique<GameSceneClearState>());
		return true;
	}

	return false;
}

// 当たり判定と衝突演出
void GameScene::HandleCollisions() {

	if (collisionManager_.CheckAllCollisions(player_.get(), enemyManager_.GetEnemies(), &particleManager_, &deathParticleManager_)) {

		// ヒットストップ
		hitStopTimer_ = 6;

		// カメラシェイク
		CController_->StartShake(0.25f, 8);

		// 衝撃波
		shockwaveEffect_.Start(player_->GetWorldPosition());
	}
}

// ゲームオーバー演出中の処理
void GameScene::UpdateGameOverState() {

	if (gameOverEffect_.Update(camera_)) {
		result_ = GameResult::GameOver;
		finished_ = true;
	}
}

// ゲームクリア演出中の処理
void GameScene::UpdateClearState() {

	if (gameClearEffect_.Update()) {
		result_ = GameResult::Clear;
		finished_ = true;
	}
}

// 状態変更
void GameScene::ChangeState(std::unique_ptr<GameSceneState> newState) {

	// 初回は現在の状態に設定
	if (!state_) {
		state_ = std::move(newState);
		return;
	}

	// それ以外は次の状態として予約
	nextState_ = std::move(newState);
}

void GameScene::Initialize(int stageNumber) {

	hitStopTimer_ = 0;

	// ゲームの記録をリセット
	ResetGameResult();

	stageNumber_ = stageNumber;

	// カメラとゲームリソースの初期化
	camera_.Initialize();
	InitializeResources();

	// ステージデータの読み込み
	LoadStageData();

	// ステージ情報を出力
	OutputStageDebugInfo();

	// ゴールを初期化
	goal_.Initialize(mapChipField_->GetMapChipPositionByIndex(stagePlacementData_.GetFlagX(), stagePlacementData_.GetFlagY()));

	GenerateBlocks();

	// プレイヤーの初期化
	InitializePlayer();

	// 敵の初期化
	InitializeEnemies();

	// カメラコントローラの初期化
	InitializeCameraController();

	// HPバーの初期化
	InitializeHpBar();

	// 背景と操作説明の初期化
	InitializePresentation();

	// エフェクトの初期化
	InitializeEffects();

	// ゲーム開始状態にする
	ChangeState(std::make_unique<GameSceneStartState>());
}

// モデルと各管理クラスを初期化
void GameScene::InitializeResources() {

	// モデルデータの生成
	modelBlock_ = Model::CreateFromOBJ("cube", true);
	modelShockwave_ = Model::CreateFromOBJ("shockwave", true);
	modelParticle_ = Model::CreateFromOBJ("plane", true);

	// ブロックの初期化
	blockManager_.Initialize(modelBlock_);

	// 衝撃波の初期化
	shockwaveEffect_.Initialize(modelShockwave_, &camera_);

	// パーティクルの初期化
	particleManager_.Initialize(modelParticle_, &camera_);

	// 敵撃破用の立体パーティクルを初期化
	deathParticleManager_.Initialize(modelBlock_, &camera_, true);

	// 溜め攻撃用パーティクルを初期化
	chargeParticleManager_.Initialize(modelParticle_, &camera_);
}

// ゲーム内エフェクトを初期化
void GameScene::InitializeEffects() {

	// エフェクトを基底クラスのポインタに登録
	effects_[0] = &gameOverEffect_;
	effects_[1] = &gameClearEffect_;
	effects_[2] = &gameStartEffect_;

	// すべてのエフェクトを初期化
	for (Effect* effect : effects_) {
		effect->Initialize();
	}
}

// プレイヤーを初期化
void GameScene::InitializePlayer() {

	// プレイヤーモデルの生成
	modelPlayer_ = Model::CreateFromOBJ("player", true);
	swordModel_ = Model::CreateFromOBJ("sword", true);

	// ダッシュ残像の初期化
	dashAfterimage_.Initialize(modelPlayer_, &camera_);

	// プレイヤーの生成
	player_ = std::make_unique<Player>();

	// プレイヤーの初期位置を取得
	Vector3 playerPosition = mapChipField_->GetMapChipPositionByIndex(stagePlacementData_.GetPlayerX(), stagePlacementData_.GetPlayerY());

	// プレイヤーの初期化
	player_->Initialize(modelPlayer_, swordModel_, &camera_, playerPosition);

	// プレイヤーに必要なオブジェクトを設定
	player_->SetMapChipField(mapChipField_.get());
	player_->SetDashAfterimage(&dashAfterimage_);
	player_->SetChargeParticleManager(&chargeParticleManager_);
	player_->SetControllable(false);
}

// ステージデータを読み込む
void GameScene::LoadStageData() {

	mapChipField_ = std::make_unique<MapChipField>();

	stageMapLoader_.LoadMap(stageNumber_, *mapChipField_);

#ifdef USE_IMGUI
	mapEditor_.SetMapSizeInputs(static_cast<int>(mapChipField_->GetNumBlockHorizontal()), static_cast<int>(mapChipField_->GetNumBlockVertical()));
#endif

	// ステージの配置データを読み込む
	stageDataLoader_.LoadFlagPosition(stageNumber_, stagePlacementData_);
	stageDataLoader_.LoadPlayerPosition(stageNumber_, stagePlacementData_);
	stageDataLoader_.LoadEnemyPositions(stageNumber_, stagePlacementData_);

	// 共通の配置データを読み込む
	stageDataLoader_.LoadStageObjects(stageNumber_, stagePlacementData_);

	// Gateの配置を読み込む
	gateOpened_ = !ApplyGatePlacement();
}

// ステージ情報をデバッグ出力
void GameScene::OutputStageDebugInfo() {

	OutputDebugStringA(("Player: " + std::to_string(stagePlacementData_.GetPlayerX()) + "," + std::to_string(stagePlacementData_.GetPlayerY()) + "\n").c_str());

	OutputDebugStringA(("Goal: " + std::to_string(stagePlacementData_.GetFlagX()) + "," + std::to_string(stagePlacementData_.GetFlagY()) + "\n").c_str());

	OutputDebugStringA(("Enemy Count: " + std::to_string(stagePlacementData_.GetEnemyPositions().size()) + "\n").c_str());
}

// 敵を初期化
void GameScene::InitializeEnemies() {

	// 敵のモデルを生成して初期化
	enemyManager_.Initialize(Model::CreateFromOBJ("enemy", true), &camera_);

	// 敵を生成
	GenerateEnemies();
}

// カメラコントローラを初期化
void GameScene::InitializeCameraController() {

	CController_ = std::make_unique<CameraController>();
	CController_->Initialize(&camera_);
	CController_->SetTarget(player_.get());

	// マップサイズに合わせてカメラの移動範囲を設定
	CController_->SetMovableAreaByMapSize(mapChipField_->GetNumBlockHorizontal(), mapChipField_->GetNumBlockVertical());

	CController_->Reset();
}

// HPバーを初期化
void GameScene::InitializeHpBar() {

	hpBar_.Initialize();

	// HPバーをオブザーバーとして登録
	player_->AddHpObserver(&hpBar_);
}

// 背景と操作説明を初期化
void GameScene::InitializePresentation() {

	// スカイドームの初期化
	modelSkyDome_ = Model::CreateFromOBJ("sky", true);
	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize(modelSkyDome_, &camera_);

	// 操作説明のスプライトを生成
	controlsSprite_ = Sprite::Create(TextureManager::Load("controls.png"), {960.0f, 0.0f});
}

// ヒットストップを更新
bool GameScene::UpdateHitStop() {

	if (hitStopTimer_ <= 0) {
		return false;
	}

	hitStopTimer_--;
	return true;
}

// パーティクルと戦闘演出を更新
void GameScene::UpdateEffects() {

	particleManager_.Update();
	deathParticleManager_.Update();
	chargeParticleManager_.Update();
	shockwaveEffect_.Update();
	dashAfterimage_.Update();
}

// ゲームシーンの状態を更新
void GameScene::UpdateSceneState() {

	if (state_) {
		state_->Update(*this);
	}

	// 状態更新が終わってから状態を切り替える
	if (nextState_) {
		state_ = std::move(nextState_);
	}
}

void GameScene::OnUpdate() {

#ifdef USE_IMGUI
	// エディターで変更があったか確認
	if (mapEditorController_.Update(
	        mapEditor_, stageNumber_, stagePlacementData_, stageDataLoader_, stageMapLoader_, stagePlacementDataSaver_, blockManager_, enemyManager_, goal_, gameStartEffect_, gameOverEffect_,
	        gameClearEffect_, hpBar_, player_.get(), mapChipField_.get(), CController_.get(), collisionManager_)) {

		settingsChanged_ = true;
	}

	// マップ編集中はゲームの進行を停止する
	if (mapEditor_.IsEditing()) {
		return;
	}

	// 編集終了後に変更があった場合
	if (settingsChanged_) {
		settingsChanged_ = false;
		RestartGame();
		return;
	}
#endif

	// ヒットストップ中はゲーム全体を停止
	if (UpdateHitStop()) {
		return;
	}

	// エフェクトの更新
	UpdateEffects();

	// ゲームシーンの状態を更新
	UpdateSceneState();
}

void GameScene::OnDraw() {

	// 3Dモデル描画前処理
	Model::PreDraw();

	DrawWorld();
	DrawEffects();

	// 3Dモデル描画後処理
	Model::PostDraw();

	// スプライト描画前処理
	Sprite::PreDraw();

	DrawUI();

	// スプライト描画後処理
	Sprite::PostDraw();
}

// 3Dオブジェクトを描画
void GameScene::DrawWorld() {

	skyDome_->Draw();

	blockManager_.Draw(camera_);
	goal_.Draw(modelBlock_, camera_);
	player_->Draw();
	enemyManager_.Draw();
}

// パーティクルと戦闘演出を描画
void GameScene::DrawEffects() {

	particleManager_.Draw();
	deathParticleManager_.Draw();
	chargeParticleManager_.Draw();
	dashAfterimage_.Draw();
	shockwaveEffect_.Draw();
}

// UIと画面演出を描画
void GameScene::DrawUI() {

	hpBar_.Draw();
	controlsSprite_->Draw();

	for (Effect* effect : effects_) {
		effect->Draw();
	}
}

GameScene::~GameScene() {

	// モデルデータの解放
	delete swordModel_;
	delete modelPlayer_;
	delete modelBlock_;
	delete modelParticle_;

	delete modelSkyDome_;

	// スプライトの解放
	delete controlsSprite_;

	delete modelShockwave_;
}

void GameScene::GenerateBlocks() { blockManager_.Generate(mapChipField_.get()); }

void GameScene::GenerateEnemies() { enemyManager_.Generate(stagePlacementData_, mapChipField_.get()); }

void GameScene::RestartGame() {
	// プレイヤーを初期位置に戻す
	Vector3 playerPosition = mapChipField_->GetMapChipPositionByIndex(stagePlacementData_.GetPlayerX(), stagePlacementData_.GetPlayerY());

	player_->ResetForRestart(playerPosition);

	// ゴールを配置し直す
	Vector3 goalPosition = mapChipField_->GetMapChipPositionByIndex(stagePlacementData_.GetFlagX(), stagePlacementData_.GetFlagY());

	goal_.SetPosition(goalPosition);

	// 門を閉じた状態に戻す
	gateOpened_ = !ApplyGatePlacement();

	// ブロックと敵を再生成する
	GenerateBlocks();
	GenerateEnemies();

	// パーティクルと戦闘演出をリセット
	ResetEffects();

	// カメラを初期位置に戻す
	CController_->Reset();

	// ゲームの記録をリセット
	ResetGameResult();

	// 演出をリセット
	gameStartEffect_.Restart();
	gameClearEffect_.Reset();
	gameOverEffect_.Reset(camera_);

	// ゲーム開始状態に戻す
	nextState_.reset();
	state_ = std::make_unique<GameSceneStartState>();
}

// ゲームの記録をリセット
void GameScene::ResetGameResult() {

	playTimer_ = 0;
	defeatedEnemyCount_ = 0;
	result_ = GameResult::None;
	finished_ = false;
}

// パーティクルと戦闘演出をリセット
void GameScene::ResetEffects() {

	particleManager_.Clear();
	deathParticleManager_.Clear();
	chargeParticleManager_.Clear();
	dashAfterimage_.Clear();
	shockwaveEffect_.Reset();

	hitStopTimer_ = 0;
}

// Gateを配置する
bool GameScene::ApplyGatePlacement() {

	bool hasGate = false;

	for (const auto& object : stagePlacementData_.GetObjects()) {

		if (object.type != StageObjectType::Gate) {
			continue;
		}

		mapChipField_->SetMapChipTypeByIndex(object.x, object.y, MapChipType::kBlock);
		mapChipField_->SetMapChipTypeByIndex(object.x, object.y + 1, MapChipType::kBlock);

		hasGate = true;
	}

	return hasGate;
}

// 門番を倒したら門を開く
void GameScene::UpdateGate() {

	if (gateOpened_ || !enemyManager_.IsGateEnemyDefeated()) {
		return;
	}

	for (const auto& object : stagePlacementData_.GetObjects()) {

		if (object.type != StageObjectType::Gate) {
			continue;
		}

		mapChipField_->SetMapChipTypeByIndex(object.x, object.y, MapChipType::kBlank);
		mapChipField_->SetMapChipTypeByIndex(object.x, object.y + 1, MapChipType::kBlank);
	}

	// ブロックの表示を更新
	blockManager_.Generate(mapChipField_.get());

	gateOpened_ = true;
}

// 敵撃破数を更新
void GameScene::UpdateDefeatedEnemyCount() { defeatedEnemyCount_ += enemyManager_.RemoveDeadEnemies(); }