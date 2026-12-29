#pragma once

#include "BlockManager.h"
#include "CameraController.h"
#include "CollisionManager.h"
#include "DashAfterimage.h"
#include "EnemyManager.h"
#include "GameClearEffect.h"
#include "GameOverEffect.h"
#include "GameSceneState.h"
#include "GameStartEffect.h"
#include "Goal.h"
#include "HpBar.h"
#include "KamataEngine.h"
#include "ParticleManager.h"
#include "Player.h"
#include "Scene.h"
#include "ShockwaveEffect.h"
#include "StageDataLoader.h"
#include "StageMapLoader.h"
#include "StagePlacementData.h"
#include "StagePlacementDataSaver.h"

#ifdef USE_IMGUI
#include "MapEditor.h"
#include "MapEditorController.h"
#endif

#include <memory>

class Effect;
class MapChipField;
class SkyDome;

enum class GameResult { None, Clear, GameOver };

/// <summary>
/// ゲームシーン
/// </summary>
class GameScene : public Scene {
public:
	// 初期化・更新・描画
	void Initialize(int stageNumber = 1);
	void OnUpdate() override;
	void OnDraw() override;
	~GameScene() override;

	// シーンの状態取得
	bool IsFinished() const override { return finished_; }
	GameResult GetResult() const { return result_; }

	// ゲームプレイ情報取得
	int GetPlayTimer() const { return playTimer_; }
	int GetDefeatedEnemyCount() const { return defeatedEnemyCount_; }
	int GetTotalEnemyCount() const { return static_cast<int>(stagePlacementData_.GetEnemyPositions().size()); }
	int GetPlayerHp() const { return player_->GetHp(); }

	// ゲームシーン状態から呼び出す処理
	void UpdateStartState();
	void UpdatePlayingState();
	void UpdateGameOverState();
	void UpdateClearState();

private:
	// ============================
	// 内部処理
	// ============================

	// 状態変更
	void ChangeState(std::unique_ptr<GameSceneState> newState);

	// ゲーム初期化
	void RestartGame();
	void LoadStageData();
	void InitializeResources();
	void InitializeEffects();
	void InitializePlayer();
	void InitializeEnemies();
	void InitializeCameraController();
	void InitializeHpBar();
	void InitializePresentation();

	// オブジェクト生成・更新
	void GenerateBlocks();
	void GenerateEnemies();
	void UpdateGameObjects();
	void UpdateGate();
	void UpdateDefeatedEnemyCount();

	// 共通更新処理
	void UpdateCommonState();

	// ゲート配置
	bool ApplyGatePlacement();

	// Gateのマップチップを設定
	bool SetGateMapChip(MapChipType type);

	// 衝突・ゲーム進行
	void HandleCollisions();
	bool CheckGameEnd();
	bool UpdateHitStop();

	// 演出・状態更新
	void UpdateEffects();
	void UpdateSceneState();
	void ResetEffects();
	void ResetGameResult();

	// 描画
	void DrawWorld();
	void DrawEffects();
	void DrawUI();

	// デバッグ
	void OutputStageDebugInfo();

	// ============================
	// メンバ変数
	// ============================

	// シーン・ステージ管理
	bool finished_ = false;
	int stageNumber_ = 1;
	GameResult result_ = GameResult::None;

	// ステージデータ
	StagePlacementData stagePlacementData_;
	StagePlacementDataSaver stagePlacementDataSaver_;
	StageDataLoader stageDataLoader_;
	StageMapLoader stageMapLoader_;

#ifdef USE_IMGUI
	// マップエディタ
	MapEditor mapEditor_;
	MapEditorController mapEditorController_;
	bool settingsChanged_ = false;
#endif

	// ゲームオブジェクト
	Goal goal_;
	BlockManager blockManager_;
	EnemyManager enemyManager_;
	CollisionManager collisionManager_;

	// プレイヤー
	std::unique_ptr<Player> player_;
	std::unique_ptr<KamataEngine::Model> modelPlayer_;
	std::unique_ptr<KamataEngine::Model> swordModel_;

	// マップ・ブロック
	std::unique_ptr<MapChipField> mapChipField_;
	std::unique_ptr<KamataEngine::Model> modelBlock_;

	// カメラ・背景
	KamataEngine::Camera camera_;
	std::unique_ptr<CameraController> CController_;
	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<KamataEngine::Model> modelSkyDome_;

	// パーティクル・エフェクト用リソース
	ParticleManager particleManager_;
	ParticleManager deathParticleManager_;
	ParticleManager chargeParticleManager_;

	ParticleManager* particleManagers_[3] = {&particleManager_, &deathParticleManager_, &chargeParticleManager_};

	DashAfterimage dashAfterimage_;
	std::unique_ptr<KamataEngine::Model> modelParticle_;
	std::unique_ptr<KamataEngine::Model> modelEnemy_;

	// 演出
	GameStartEffect gameStartEffect_;
	GameClearEffect gameClearEffect_;
	GameOverEffect gameOverEffect_;
	ShockwaveEffect shockwaveEffect_;
	Effect* effects_[3] = {};
	std::unique_ptr<KamataEngine::Model> modelShockwave_;

	// UI
	HpBar hpBar_;
	std::unique_ptr<KamataEngine::Sprite> controlsSprite_;

	// ゲーム進行情報
	int playTimer_ = 0;
	int defeatedEnemyCount_ = 0;
	int hitStopTimer_ = 0;
	bool gateOpened_ = false;

	// ゲームシーン状態
	std::unique_ptr<GameSceneState> state_;
	std::unique_ptr<GameSceneState> nextState_;
};