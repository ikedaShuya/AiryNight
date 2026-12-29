#pragma once

#ifdef USE_IMGUI

struct ImVec2;

class BlockManager;
class CameraController;
class CollisionManager;
class EnemyManager;
class GameClearEffect;
class GameOverEffect;
class GameStartEffect;
class Goal;
class HpBar;
class MapChipField;
class MapEditor;
class Player;
class StageDataLoader;
class StageMapLoader;
class StagePlacementData;
class StagePlacementDataSaver;

class MapEditorController {
public:
	bool Update(
	    MapEditor& mapEditor, int& stageNumber, StagePlacementData& placementData, StageDataLoader& dataLoader, StageMapLoader& mapLoader, StagePlacementDataSaver& dataSaver,
	    BlockManager& blockManager, EnemyManager& enemyManager, Goal& goal, GameStartEffect& gameStartEffect, GameOverEffect& gameOverEffect, GameClearEffect& gameClearEffect, HpBar& hpBar,
	    Player* player, MapChipField* mapChipField, CameraController* cameraController, CollisionManager& collisionManager);

private:

	// オブジェクトを配置できるか判定
	static bool CanPlaceObject(int selectedObjectType, int x, int y, StagePlacementData& placementData, MapChipField* mapChipField);

	bool UpdatePlayerDebug(Player* player);

	void UpdateEnemyDebug(EnemyManager& enemyManager);

	bool UpdateCombatDebug(Player* player);

	void UpdateGoalDebug(Goal& goal);

	void UpdateCameraDebug(CameraController* cameraController);

	void UpdateEffectDebug(GameStartEffect& gameStartEffect, GameOverEffect& gameOverEffect, GameClearEffect& gameClearEffect);

	void UpdateHpBarDebug(HpBar& hpBar);
	void UpdateParticleDebug(CollisionManager& collisionManager);

	void UpdateSaveControls(MapEditor& mapEditor, int stageNumber, StagePlacementData& placementData, StagePlacementDataSaver& dataSaver, MapChipField* mapChipField);

	void UpdateObjectLegend();

	void UpdateMapInfo(MapEditor& mapEditor, MapChipField* mapChipField);

	void UpdateMapZoom(MapEditor& mapEditor);

	void UpdateRangeSelect(MapEditor& mapEditor);

	void UpdateEditMode(MapEditor& mapEditor);

	void UpdateEditorMode(MapEditor& mapEditor, int& editorMode);

	void UpdateObjectType(MapEditor& mapEditor);

	void UpdateToolSelection(MapEditor& mapEditor, int& editMapType);

	void ApplyMapSize(
	    MapEditor& mapEditor, int& mapWidthInput, int& mapHeightInput, StagePlacementData& placementData, BlockManager& blockManager, EnemyManager& enemyManager, Player* player, Goal& goal,
	    CameraController* cameraController, MapChipField* mapChipField);

	bool UpdateStageSelection(
	    MapEditor& mapEditor, int& stageNumber, StagePlacementData& placementData, StageDataLoader& dataLoader, StageMapLoader& mapLoader, BlockManager& blockManager, EnemyManager& enemyManager,
	    Goal& goal, Player* player, MapChipField* mapChipField, CameraController* cameraController);

	bool UpdateMapSizeControls(
	    MapEditor& mapEditor, StagePlacementData& placementData, BlockManager& blockManager, EnemyManager& enemyManager, Player* player, Goal& goal, CameraController* cameraController,
	    MapChipField* mapChipField);

	bool UpdateObjectPlacement(
	    bool canEditMap, int mouseX, int mouseY, int selectedObjectType, StagePlacementData& placementData, MapChipField* mapChipField, Player* player, CameraController* cameraController, Goal& goal,
	    EnemyManager& enemyManager);

	bool UpdateMapEditing(
	    MapEditor& mapEditor, bool canEditMap, int mouseX, int mouseY, int editMapType, StagePlacementData& placementData, MapChipField* mapChipField, BlockManager& blockManager,
	    bool& needsBlockGenerate);

	void DrawMap(
	    MapEditor& mapEditor, StagePlacementData& placementData, MapChipField* mapChipField, int editorMode, int editMapType, bool canEditMap, bool isHovered, int mouseX, int mouseY, float cellSize,
	    ImVec2 mapStart);
};

#endif