#include "GameScene.h"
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

	defeatedEnemyCount_ += enemyManager_.RemoveDeadEnemies();

	CController_->Update();
	blockManager_.Update();
	player_->Update();

	// 演出が終わったら操作を許可してプレイ状態へ
	if (gameStartEffect_.IsFinished()) {
		player_->SetControllable(true);
		playTimer_++;
		ChangeState(std::make_unique<GameScenePlayingState>());
	}
}

// ゲームプレイ中の処理
void GameScene::UpdatePlayingState() {

	// プレイヤー死亡判定
	if (player_->GetHp() <= 0) {
		gameOverEffect_.Start(camera_);
		player_->SetControllable(false);
		ChangeState(std::make_unique<GameSceneGameOverState>());
		return;
	}

	// ゴール判定
	Vector3 playerPosition = player_->GetWorldPosition();

	if (goal_.IsPlayerInGoalRange(playerPosition) && gateOpened_) {
		gameClearEffect_.Start();
		player_->SetControllable(false);
		ChangeState(std::make_unique<GameSceneClearState>());
		return;
	}

	playTimer_++;

	skyDome_->Update();

	defeatedEnemyCount_ += enemyManager_.RemoveDeadEnemies();

	// 門番を倒したら門を開く
	if (!gateOpened_ && enemyManager_.IsGateEnemyDefeated()) {

		for (const auto& object : stagePlacementData_.GetObjects()) {
			if (object.type == StageObjectType::Gate) {
				mapChipField_->SetMapChipTypeByIndex(object.x, object.y, MapChipType::kBlank);
				mapChipField_->SetMapChipTypeByIndex(object.x, object.y + 1, MapChipType::kBlank);
			}
		}

		// ブロックの表示を更新
		blockManager_.Generate(mapChipField_.get());

		gateOpened_ = true;
	}

	CController_->Update();
	blockManager_.Update();

	player_->Update();

	enemyManager_.Update(player_.get());

	// 全ての当たり判定を行う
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
	if (!state_) {
		state_ = std::move(newState);
	} else {
		nextState_ = std::move(newState);
	}
}

void GameScene::Initialize(int stageNumber) {

	hitStopTimer_ = 0;

	stageNumber_ = stageNumber;

	// Stage1以外は門を開放済みにする
	gateOpened_ = (stageNumber_ != 1);

	// カメラの初期化
	camera_.Initialize();

	// ブロックモデルデータの生成
	modelBlock_ = Model::CreateFromOBJ("cube", true);
	blockManager_.Initialize(modelBlock_);

	// 強攻撃の衝撃波モデル
	modelShockwave_ = Model::CreateFromOBJ("shockwave", true);

	// 強攻撃の衝撃波を初期化
	shockwaveEffect_.Initialize(modelShockwave_, &camera_);

	// パーティクル用モデルの生成
	modelParticle_ = Model::CreateFromOBJ("plane", true);

	// パーティクルの初期化
	particleManager_.Initialize(modelParticle_, &camera_);

	// 敵撃破用の立体パーティクルを初期化
	deathParticleManager_.Initialize(modelBlock_, &camera_, true);

	// 溜め攻撃用パーティクルの初期化
	chargeParticleManager_.Initialize(modelParticle_, &camera_);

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
	bool hasGate = false;

	for (const auto& object : stagePlacementData_.GetObjects()) {
		if (object.type == StageObjectType::Gate) {
			mapChipField_->SetMapChipTypeByIndex(object.x, object.y, MapChipType::kBlock);
			mapChipField_->SetMapChipTypeByIndex(object.x, object.y + 1, MapChipType::kBlock);
			hasGate = true;
		}
	}

	// Gateがなければゴールを解放
	gateOpened_ = !hasGate;

	OutputDebugStringA(("Player: " + std::to_string(stagePlacementData_.GetPlayerX()) + "," + std::to_string(stagePlacementData_.GetPlayerY()) + "\n").c_str());

	OutputDebugStringA(("Goal: " + std::to_string(stagePlacementData_.GetFlagX()) + "," + std::to_string(stagePlacementData_.GetFlagY()) + "\n").c_str());

	OutputDebugStringA(("Enemy Count: " + std::to_string(stagePlacementData_.GetEnemyPositions().size()) + "\n").c_str());

	// ゴールを初期化
	goal_.Initialize(mapChipField_->GetMapChipPositionByIndex(stagePlacementData_.GetFlagX(), stagePlacementData_.GetFlagY()));

	GenerateBlocks();

	// 3Dモデルデータの生成
	modelPlayer_ = Model::CreateFromOBJ("player", true);

	// ダッシュ残像の初期化
	dashAfterimage_.Initialize(modelPlayer_, &camera_);

	swordModel_ = Model::CreateFromOBJ("sword", true);

	// 自キャラの生成
	player_ = std::make_unique<Player>();

	Vector3 playerPosition = mapChipField_->GetMapChipPositionByIndex(stagePlacementData_.GetPlayerX(), stagePlacementData_.GetPlayerY());

	// 自キャラの初期化
	player_->Initialize(modelPlayer_, swordModel_, &camera_, playerPosition);

	player_->SetMapChipField(mapChipField_.get());

	// ダッシュ残像をプレイヤーに設定
	player_->SetDashAfterimage(&dashAfterimage_);

	// 溜め攻撃用パーティクルをプレイヤーに設定
	player_->SetChargeParticleManager(&chargeParticleManager_);

	// ゲーム開始演出中は操作できないようにする
	player_->SetControllable(false);

	// 敵のモデル
	enemyManager_.Initialize(Model::CreateFromOBJ("enemy", true), &camera_);

	// 敵を生成
	GenerateEnemies();

	// カメラコントローラの初期化
	CController_ = std::make_unique<CameraController>();
	CController_->Initialize(&camera_);
	CController_->SetTarget(player_.get());

	// マップサイズに合わせてカメラの移動範囲を設定
	CController_->SetMovableAreaByMapSize(mapChipField_->GetNumBlockHorizontal(), mapChipField_->GetNumBlockVertical());
	CController_->Reset();

	// HPバー関連の処理の初期化
	hpBar_.Initialize();

	// HPバーをオブザーバーとして登録
	player_->AddHpObserver(&hpBar_);

	modelSkyDome_ = Model::CreateFromOBJ("sky", true);
	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize(modelSkyDome_, &camera_);

	controlsSprite_ = Sprite::Create(TextureManager::Load("controls.png"), {960.0f, 0.0f});

	// エフェクトを基底クラスのポインタに登録
	effects_[0] = &gameOverEffect_;
	effects_[1] = &gameClearEffect_;
	effects_[2] = &gameStartEffect_;

	// すべてのエフェクトを初期化
	for (int i = 0; i < 3; i++) {
		effects_[i]->Initialize();
	}

	// ゲーム開始状態にする
	ChangeState(std::make_unique<GameSceneStartState>());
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
	if (hitStopTimer_ > 0) {
		hitStopTimer_--;
		return;
	}

	// パーティクルの更新
	particleManager_.Update();
	deathParticleManager_.Update();
	chargeParticleManager_.Update();
	shockwaveEffect_.Update();
	dashAfterimage_.Update();

	// 現在の状態を更新
	if (state_) {
		state_->Update(*this);
	}

	// 状態更新が終わってから状態を切り替える
	if (nextState_) {
		state_ = std::move(nextState_);
	}
}

void GameScene::OnDraw() {

	// 3Dモデル描画前処理
	Model::PreDraw();

	skyDome_->Draw();

	// ブロックの描画
	blockManager_.Draw(camera_);

	// ゴールの旗を描画
	goal_.Draw(modelBlock_, camera_);

	// 自キャラの描画
	player_->Draw();

	enemyManager_.Draw();

	// パーティクルの描画
	particleManager_.Draw();
	deathParticleManager_.Draw();
	chargeParticleManager_.Draw();
	dashAfterimage_.Draw();
	shockwaveEffect_.Draw();

	// 3Dモデル描画後処理
	Model::PostDraw();

	// スプライト描画前処理
	Sprite::PreDraw();

	// HPバー描画
	hpBar_.Draw();
	controlsSprite_->Draw();

	// すべてのエフェクトを描画
	for (int i = 0; i < 3; i++) {
		effects_[i]->Draw();
	}

	// スプライト描画後処理
	Sprite::PostDraw();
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
	bool hasGate = false;

	for (const auto& object : stagePlacementData_.GetObjects()) {
		if (object.type == StageObjectType::Gate) {
			mapChipField_->SetMapChipTypeByIndex(object.x, object.y, MapChipType::kBlock);
			mapChipField_->SetMapChipTypeByIndex(object.x, object.y + 1, MapChipType::kBlock);
			hasGate = true;
		}
	}

	gateOpened_ = !hasGate;

	// ブロックと敵を再生成する
	GenerateBlocks();
	GenerateEnemies();

	// パーティクルと残っている戦闘演出を消す
	particleManager_.Clear();
	deathParticleManager_.Clear();
	chargeParticleManager_.Clear();
	dashAfterimage_.Clear();
	shockwaveEffect_.Reset();
	hitStopTimer_ = 0;

	// カメラを初期位置に戻す
	CController_->Reset();

	// ゲームの記録をリセット
	playTimer_ = 0;
	defeatedEnemyCount_ = 0;
	result_ = GameResult::None;
	finished_ = false;

	// 演出をリセット
	gameStartEffect_.Restart();
	gameClearEffect_.Reset();
	gameOverEffect_.Reset(camera_);

	// ゲーム開始状態に戻す
	nextState_.reset();
	state_ = std::make_unique<GameSceneStartState>();
}