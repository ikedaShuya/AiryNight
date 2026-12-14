#include "MapEditorController.h"
#include "BlockManager.h"
#include "CameraController.h"
#include "CollisionManager.h"
#include "EnemyManager.h"
#include "GameClearEffect.h"
#include "GameOverEffect.h"
#include "GameStartEffect.h"
#include "Goal.h"
#include "HpBar.h"
#include "MapChipField.h"
#include "MapEditor.h"
#include "Player.h"
#include "StageDataLoader.h"
#include "StageMapLoader.h"
#include "StagePlacementData.h"
#include "StagePlacementDataSaver.h"

#ifdef USE_IMGUI
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace KamataEngine;

bool MapEditorController::Update(
    MapEditor& mapEditor, int& stageNumber, StagePlacementData& placementData, StageDataLoader& dataLoader, StageMapLoader& mapLoader, StagePlacementDataSaver& dataSaver, BlockManager& blockManager,
    EnemyManager& enemyManager, Goal& goal, GameStartEffect& gameStartEffect, GameOverEffect& gameOverEffect, GameClearEffect& gameClearEffect, HpBar& hpBar, Player* player,
    MapChipField* mapChipField, CameraController* cameraController, CollisionManager& collisionManager) {

	bool changed = false;

	ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_Always);
	ImGui::Begin("Editor");

	if (ImGui::BeginTabBar("EditorTabs")) {

		if (ImGui::BeginTabItem("Map Editor")) {

			ImGui::SetWindowSize(ImVec2(1000, 650), ImGuiCond_Always);

			ImGui::BeginChild("EditorSettings", ImVec2(330, 0), true);

			UpdateEditMode(mapEditor);

			ImGui::Spacing();
			ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "STAGE");
			ImGui::Separator();

			changed |= UpdateStageSelection(mapEditor, stageNumber, placementData, dataLoader, mapLoader, blockManager, enemyManager, goal, player, mapChipField, cameraController);

			// 編集モード
			ImGui::Spacing();
			ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "EDIT MODE");
			ImGui::Separator();

			int editorMode = mapEditor.GetEditorMode();
			int editMapType = mapEditor.GetEditMapType();

			UpdateEditorMode(mapEditor, editorMode);

			// 配置するオブジェクトの種類
			if (editorMode == 1) {
				UpdateObjectType(mapEditor);
			}

			ImGui::Separator();

			if (editorMode == 0) {
				UpdateToolSelection(mapEditor, editMapType);
			}

			ImGui::Separator();

			UpdateRangeSelect(mapEditor);

			changed |= UpdateMapSizeControls(mapEditor, placementData, blockManager, enemyManager, player, goal, cameraController, mapChipField);

			UpdateMapZoom(mapEditor);

			ImGui::EndChild();

			ImGui::SameLine();

			ImGui::BeginChild("EditorMapArea", ImVec2(0, 0), true);

			ImGui::Separator();

			UpdateMapInfo(mapEditor, mapChipField);

			UpdateObjectLegend();

			float cellSize = mapEditor.GetMapCellSize();

			float mapWidth = mapChipField->GetNumBlockHorizontal() * cellSize;
			float mapHeight = mapChipField->GetNumBlockVertical() * cellSize;

			float canvasHeight = ImGui::GetContentRegionAvail().y - 45.0f;

			if (canvasHeight < 150.0f) {
				canvasHeight = 150.0f;
			}

			ImGui::BeginChild("MapCanvasArea", ImVec2(0, canvasHeight), true, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_AlwaysVerticalScrollbar);

			// 編集エリアの空きサイズを取得
			ImVec2 canvasAvail = ImGui::GetContentRegionAvail();

			// マップが小さい場合だけ中央に配置
			float offsetX = (std::max)(0.0f, (canvasAvail.x - mapWidth) * 0.5f);
			float offsetY = (std::max)(0.0f, (canvasAvail.y - mapHeight) * 0.5f);

			// 現在のカーソル位置に余白を加える
			ImVec2 cursorPos = ImGui::GetCursorPos();

			ImGui::SetCursorPos(ImVec2(cursorPos.x + offsetX, cursorPos.y + offsetY));

			// マップの描画開始位置
			ImVec2 mapStart = ImGui::GetCursorScreenPos();

			ImGui::InvisibleButton("MapCanvas", ImVec2(mapWidth, mapHeight));

			bool isHovered = ImGui::IsItemHovered();

			bool canEditMap = isHovered && mapEditor.IsEditing();

			// Edit ModeがOFFになったら範囲選択を解除
			if (!mapEditor.IsEditing() && mapEditor.IsSelectingMapRange()) {
				mapEditor.CancelMapRangeSelection();
			}

			// マップ編集エリア上ではマウスポインターを非表示
			if (isHovered) {
				ImGui::SetMouseCursor(ImGuiMouseCursor_None);
			}

			ImVec2 mousePosition = ImGui::GetIO().MousePos;

			int mouseX = static_cast<int>((mousePosition.x - mapStart.x) / cellSize);
			int mouseY = static_cast<int>((mousePosition.y - mapStart.y) / cellSize);

			if (mouseX < 0) {
				mouseX = 0;
			}
			if (mouseX >= static_cast<int>(mapChipField->GetNumBlockHorizontal())) {
				mouseX = static_cast<int>(mapChipField->GetNumBlockHorizontal()) - 1;
			}
			if (mouseY < 0) {
				mouseY = 0;
			}
			if (mouseY >= static_cast<int>(mapChipField->GetNumBlockVertical())) {
				mouseY = static_cast<int>(mapChipField->GetNumBlockVertical()) - 1;
			}

			// オブジェクト配置・削除
			if (editorMode == 1) {
				changed |= UpdateObjectPlacement(canEditMap, mouseX, mouseY, mapEditor.GetSelectedObjectType(), placementData, mapChipField, player, cameraController, goal, enemyManager);
			}

			// ブロック再生成が必要か
			static bool needsBlockGenerate = false;

			// マップ編集
			if (editorMode == 0) {
				changed |= UpdateMapEditing(mapEditor, canEditMap, mouseX, mouseY, editMapType, placementData, mapChipField, blockManager, needsBlockGenerate);
			}

			// マウスを離したらブロックを一度だけ再生成
			if (needsBlockGenerate && ImGui::IsMouseReleased(0)) {
				blockManager.Generate(mapChipField);
				needsBlockGenerate = false;
			}

			// マップ描画
			DrawMap(mapEditor, placementData, mapChipField, editorMode, editMapType, canEditMap, isHovered, mouseX, mouseY, cellSize, mapStart);

			ImGui::EndChild();

			UpdateSaveControls(mapEditor, stageNumber, placementData, dataSaver, mapChipField);

			ImGui::EndChild();

			// Map Editorタブを終了
			ImGui::EndTabItem();
		}

		changed |= UpdatePlayerDebug(player);

		UpdateEnemyDebug(enemyManager);

		changed |= UpdateCombatDebug(player);

		UpdateGoalDebug(goal);

		UpdateCameraDebug(cameraController);

		UpdateEffectDebug(gameStartEffect, gameOverEffect, gameClearEffect);

		UpdateHpBarDebug(hpBar);

		UpdateParticleDebug(collisionManager);

		// タブ全体を終了
		ImGui::EndTabBar();
	}

	// ウィンドウを終了
	ImGui::End();

	return changed;
}

bool MapEditorController::UpdateObjectPlacement(
    bool canEditMap, int mouseX, int mouseY, int selectedObjectType, StagePlacementData& placementData, MapChipField* mapChipField, Player* player, CameraController* cameraController, Goal& goal,
    EnemyManager& enemyManager) {

	bool changed = false;

	StageObjectType type = static_cast<StageObjectType>(selectedObjectType);

	// 左クリックで配置
	if (canEditMap && ImGui::IsMouseClicked(0)) {

		// ブロックがあるマス、または別のオブジェクトがあるマスには配置しない
		bool canPlace = mapChipField->GetMapChipTypeByIndex(mouseX, mouseY) == MapChipType::kBlank && !placementData.HasAnyObject(mouseX, mouseY);

		if (type == StageObjectType::Gate) {
			canPlace = canPlace && mouseY + 1 < static_cast<int>(mapChipField->GetNumBlockVertical()) && mapChipField->GetMapChipTypeByIndex(mouseX, mouseY + 1) == MapChipType::kBlank &&
			           !placementData.HasAnyObject(mouseX, mouseY + 1);
		}

		if (canPlace) {

			if (type == StageObjectType::Player) {

				placementData.SetPlayerPosition(mouseX, mouseY);

				Vector3 position = mapChipField->GetMapChipPositionByIndex(mouseX, mouseY);
				player->SetPosition(position);
				cameraController->Reset();

			} else if (type == StageObjectType::Goal) {

				placementData.SetFlagPosition(mouseX, mouseY);

				Vector3 position = mapChipField->GetMapChipPositionByIndex(mouseX, mouseY);
				goal.SetPosition(position);

			} else {

				placementData.AddObject(type, mouseX, mouseY);

				if (type == StageObjectType::Enemy) {
					enemyManager.Generate(placementData, mapChipField);
				}
			}

			changed = true;
		}
	}

	// 右クリックで削除
	if (canEditMap && ImGui::IsMouseClicked(1)) {

		bool hadObject = placementData.HasAnyObject(mouseX, mouseY);

		placementData.RemoveObject(type, mouseX, mouseY);

		if (hadObject) {
			changed = true;
		}

		if (type == StageObjectType::Player) {

			Vector3 position = mapChipField->GetMapChipPositionByIndex(placementData.GetPlayerX(), placementData.GetPlayerY());

			player->SetPosition(position);
			cameraController->Reset();

		} else if (type == StageObjectType::Goal) {

			Vector3 position = mapChipField->GetMapChipPositionByIndex(placementData.GetFlagX(), placementData.GetFlagY());

			goal.SetPosition(position);

		} else if (type == StageObjectType::Enemy) {

			enemyManager.Generate(placementData, mapChipField);
		}
	}

	return changed;
}

bool MapEditorController::UpdateMapEditing(
    MapEditor& mapEditor, bool canEditMap, int mouseX, int mouseY, int editMapType, StagePlacementData& placementData, MapChipField* mapChipField, BlockManager& blockManager,
    bool& needsBlockGenerate) {

	bool changed = false;

	if (mapEditor.IsRangeSelectMode()) {

		if (canEditMap && ImGui::IsMouseClicked(0)) {
			mapEditor.SetSelectingMapRange(true);
			mapEditor.SetRangeStart(mouseX, mouseY);
		}

		if (mapEditor.IsSelectingMapRange() && ImGui::IsMouseDown(0)) {
			mapEditor.SetRangeEnd(mouseX, mouseY);
		}

		if (mapEditor.IsSelectingMapRange() && ImGui::IsMouseReleased(0)) {

			mapEditor.SetRangeEnd(mouseX, mouseY);

			int minX = mapEditor.GetRangeStartX();
			int maxX = mapEditor.GetRangeEndX();
			int minY = mapEditor.GetRangeStartY();
			int maxY = mapEditor.GetRangeEndY();

			if (minX > maxX) {
				int temp = minX;
				minX = maxX;
				maxX = temp;
			}

			if (minY > maxY) {
				int temp = minY;
				minY = maxY;
				maxY = temp;
			}

			MapChipType type = MapChipType::kBlank;

			if (editMapType == 1) {
				type = MapChipType::kBlock;
			}

			bool mapChanged = false;

			for (int y = minY; y <= maxY; y++) {
				for (int x = minX; x <= maxX; x++) {

					if (type == MapChipType::kBlock && placementData.HasAnyObject(x, y)) {
						continue;
					}

					if (mapChipField->GetMapChipTypeByIndex(x, y) == type) {
						continue;
					}

					mapChipField->SetMapChipTypeByIndex(x, y, type);
					mapChanged = true;
				}
			}

			if (mapChanged) {
				blockManager.Generate(mapChipField);
				changed = true;
			}

			mapEditor.SetSelectingMapRange(false);
		}

	} else {

		if (canEditMap && ImGui::IsMouseDown(0)) {

			MapChipType type = MapChipType::kBlank;

			if (editMapType == 1) {
				type = MapChipType::kBlock;
			}

			if (mapChipField->GetMapChipTypeByIndex(mouseX, mouseY) != type) {

				if (type == MapChipType::kBlock && placementData.HasAnyObject(mouseX, mouseY)) {
					// 何もしない
				} else {

					mapChipField->SetMapChipTypeByIndex(mouseX, mouseY, type);
					needsBlockGenerate = true;

					changed = true;
				}
			}
		}
	}

	return changed;
}

bool MapEditorController::UpdateStageSelection(
    MapEditor& mapEditor, int& stageNumber, StagePlacementData& placementData, StageDataLoader& dataLoader, StageMapLoader& mapLoader, BlockManager& blockManager, EnemyManager& enemyManager,
    Goal& goal, Player* player, MapChipField* mapChipField, CameraController* cameraController) {

	const char* stages[] = {"Stage 1", "Stage 2", "Stage 3"};

	int selectedStage = stageNumber - 1;

	ImGui::Text("Current Stage");
	ImGui::SameLine();

	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "STAGE %d", stageNumber);

	ImGui::SetNextItemWidth(-1.0f);

	if (!ImGui::Combo("##Stage", &selectedStage, stages, 3)) {
		return false;
	}

	stageNumber = selectedStage + 1;

	// マップを読み込む
	mapLoader.LoadMap(stageNumber, *mapChipField);

	mapEditor.SetMapSizeInputs(static_cast<int>(mapChipField->GetNumBlockHorizontal()), static_cast<int>(mapChipField->GetNumBlockVertical()));

	blockManager.Generate(mapChipField);

	// 既存の配置データを読み込む
	dataLoader.LoadFlagPosition(stageNumber, placementData);
	dataLoader.LoadPlayerPosition(stageNumber, placementData);
	dataLoader.LoadEnemyPositions(stageNumber, placementData);

	// 共通の配置データを読み込む
	dataLoader.LoadStageObjects(stageNumber, placementData);

	// ゴールの位置を更新
	goal.SetPosition(mapChipField->GetMapChipPositionByIndex(placementData.GetFlagX(), placementData.GetFlagY()));

	// 敵を再生成
	enemyManager.Generate(placementData, mapChipField);

	// プレイヤーの位置を更新
	Vector3 playerPosition = mapChipField->GetMapChipPositionByIndex(placementData.GetPlayerX(), placementData.GetPlayerY());

	player->SetPosition(playerPosition);

	// カメラの範囲と位置を更新
	cameraController->SetMovableAreaByMapSize(mapChipField->GetNumBlockHorizontal(), mapChipField->GetNumBlockVertical());

	cameraController->Reset();

	return true;
}

#endif