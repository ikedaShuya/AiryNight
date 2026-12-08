#include "MapEditorController.h"
#include <algorithm>
#include <cmath>

#ifdef USE_IMGUI
#include <imgui.h>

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

			bool isEditing = mapEditor.IsEditing();

			ImGui::Spacing();

			if (ImGui::Checkbox("Edit Mode", &isEditing)) {
				mapEditor.SetEditing(isEditing);
			}

			ImGui::SameLine();

			if (isEditing) {
				ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.5f, 1.0f), "ENABLED");
			} else {
				ImGui::TextDisabled("DISABLED");
			}

			ImGui::Separator();

			ImGui::Spacing();
			ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "STAGE");
			ImGui::Separator();

			// ステージ切り替え
			const char* stages[] = {"Stage 1", "Stage 2", "Stage 3"};

			int selectedStage = stageNumber - 1;

			ImGui::Text("Current Stage");
			ImGui::SameLine();

			ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "STAGE %d", stageNumber);

			ImGui::SetNextItemWidth(-1.0f);

			if (ImGui::Combo("##Stage", &selectedStage, stages, 3)) {

				changed = true;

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
			}

			// 編集モード
			ImGui::Spacing();
			ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "EDIT MODE");
			ImGui::Separator();

			int editorMode = mapEditor.GetEditorMode();
			int editMapType = mapEditor.GetEditMapType();

			// 編集モード切り替えボタン
			float modeButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;

			ImGui::Spacing();

			if (editorMode == 0) {
				ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "CURRENT: MAP MODE");
			} else {
				ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), "CURRENT: OBJECT MODE");
			}

			ImGui::Spacing();

			// Map Mode
			if (editorMode == 0) {
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.75f, 1.0f));
			}

			if (ImGui::Button("Map Mode", ImVec2(modeButtonWidth, 32))) {
				editorMode = 0;
			}

			if (editorMode == 0) {
				ImGui::PopStyleColor();
			}

			ImGui::SameLine();

			// Object Mode
			if (editorMode == 1) {
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.75f, 1.0f));
			}

			if (ImGui::Button("Object Mode", ImVec2(modeButtonWidth, 32))) {
				editorMode = 1;
			}

			if (editorMode == 1) {
				ImGui::PopStyleColor();
			}

			mapEditor.SetEditorMode(editorMode);

			// 配置するオブジェクトの種類
			if (editorMode == 1) {

				ImGui::Spacing();
				ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "OBJECT TYPE");
				ImGui::Separator();

				int selectedObjectType = mapEditor.GetSelectedObjectType();

				float objectButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;

				const char* objectNames[] = {"Player", "Enemy", "Goal", "Treasure", "Trap", "Item", "Gate"};

				for (int i = 0; i < 7; i++) {
					if (selectedObjectType == i) {
						ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.75f, 1.0f));
					}

					if (ImGui::Button(objectNames[i], ImVec2(objectButtonWidth, 40))) {
						selectedObjectType = i;
					}

					if (selectedObjectType == i) {
						ImGui::PopStyleColor();
					}

					if (i % 2 == 0) {
						ImGui::SameLine();
					}
				}

				mapEditor.SetSelectedObjectType(selectedObjectType);
			}

			ImGui::Separator();

			if (editorMode == 0) {
				ImGui::Spacing();
				ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "TOOL");
				ImGui::Separator();

				float toolButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;

				if (editMapType == 0) {
					ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.75f, 1.0f));
				}
				if (ImGui::Button("Empty", ImVec2(toolButtonWidth, 40))) {
					editMapType = 0;
				}
				if (editMapType == 0) {
					ImGui::PopStyleColor();
				}

				ImGui::SameLine();

				if (editMapType == 1) {
					ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.75f, 1.0f));
				}
				if (ImGui::Button("Block", ImVec2(toolButtonWidth, 40))) {
					editMapType = 1;
				}
				if (editMapType == 1) {
					ImGui::PopStyleColor();
				}

				mapEditor.SetEditMapType(editMapType);
			}

			ImGui::Separator();

			// 範囲選択
			ImGui::Spacing();
			ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "SELECTION");
			ImGui::Separator();

			bool isRangeSelectMode = mapEditor.IsRangeSelectMode();

			if (ImGui::Checkbox("Range Select", &isRangeSelectMode)) {
				mapEditor.SetRangeSelectMode(isRangeSelectMode);
			}

			ImGui::SameLine();

			if (isRangeSelectMode) {
				ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.5f, 1.0f), "ON");
			} else {
				ImGui::TextDisabled("OFF");
			}

			ImGui::Separator();

			// マップサイズ変更
			ImGui::Spacing();
			ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "MAP SIZE");
			ImGui::Separator();
			int mapWidthInput = mapEditor.GetMapWidthInput();
			int mapHeightInput = mapEditor.GetMapHeightInput();

			float inputWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;

			// Width
			ImGui::BeginGroup();
			ImGui::Text("Width");
			ImGui::SetNextItemWidth(inputWidth);
			ImGui::InputInt("##MapWidth", &mapWidthInput, 1, 10);
			ImGui::EndGroup();

			ImGui::SameLine();

			// Height
			ImGui::BeginGroup();
			ImGui::Text("Height");
			ImGui::SetNextItemWidth(inputWidth);
			ImGui::InputInt("##MapHeight", &mapHeightInput, 1, 10);
			ImGui::EndGroup();

			ImGui::Text("Presets");

			float presetButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2.0f) / 3.0f;

			if (ImGui::Button("60 x 25", ImVec2(presetButtonWidth, 30))) {
				mapWidthInput = 60;
				mapHeightInput = 25;
			}

			ImGui::SameLine();

			if (ImGui::Button("100 x 35", ImVec2(presetButtonWidth, 30))) {
				mapWidthInput = 100;
				mapHeightInput = 35;
			}

			ImGui::SameLine();

			if (ImGui::Button("150 x 50", ImVec2(presetButtonWidth, 30))) {
				mapWidthInput = 150;
				mapHeightInput = 50;
			}

			mapEditor.SetMapSizeInputs(mapWidthInput, mapHeightInput);

			if (ImGui::Button("Apply Map Size", ImVec2(-1.0f, 32.0f))) {

				changed = true;

				if (mapWidthInput < 1) {
					mapWidthInput = 1;
				}
				if (mapHeightInput < 1) {
					mapHeightInput = 1;
				}
				if (mapWidthInput > 500) {
					mapWidthInput = 500;
				}
				if (mapHeightInput > 200) {
					mapHeightInput = 200;
				}

				// 変更前のマップサイズを取得
				uint32_t oldWidth = mapChipField->GetNumBlockHorizontal();
				uint32_t oldHeight = mapChipField->GetNumBlockVertical();

				// マップ全体を新しいサイズに変更
				mapChipField->ResizeMap(static_cast<uint32_t>(mapWidthInput), static_cast<uint32_t>(mapHeightInput));

				mapEditor.SetMapSizeInputs(mapWidthInput, mapHeightInput);

				// 配置物もマップと同じ割合で移動
				std::vector<StagePlacementData::ObjectPosition> objects = placementData.GetObjects();

				placementData.ClearObjects();

				for (const StagePlacementData::ObjectPosition& object : objects) {

					int newX = 0;
					int newY = 0;

					// X座標を変換
					if (oldWidth > 1) {
						newX = (object.x * (mapWidthInput - 1) + static_cast<int>((oldWidth - 1) / 2)) / static_cast<int>(oldWidth - 1);
					}

					// Y座標を変換
					if (oldHeight > 1) {
						newY = (object.y * (mapHeightInput - 1) + static_cast<int>((oldHeight - 1) / 2)) / static_cast<int>(oldHeight - 1);
					}

					// マップ内に収める
					newX = (std::max)(0, (std::min)(newX, mapWidthInput - 1));
					newY = (std::max)(0, (std::min)(newY, mapHeightInput - 1));

					// すべての配置物がブロックに埋まらないようにする
					int bestX = -1;
					int bestY = -1;
					int bestDistance = 999999;

					for (int y = 0; y < mapHeightInput; y++) {
						for (int x = 0; x < mapWidthInput; x++) {

							if (mapChipField->GetMapChipTypeByIndex(x, y) == MapChipType::kBlock) {
								continue;
							}

							if (placementData.HasAnyObject(x, y)) {
								continue;
							}

							int distanceX = x - newX;
							if (distanceX < 0) {
								distanceX = -distanceX;
							}

							int distanceY = y - newY;
							if (distanceY < 0) {
								distanceY = -distanceY;
							}

							int distance = distanceX + distanceY;

							if (distance < bestDistance) {
								bestDistance = distance;
								bestX = x;
								bestY = y;
							}
						}
					}

					if (bestX != -1) {
						placementData.AddObject(object.type, bestX, bestY);
					}
				}

				// ブロックを再生成
				blockManager.Generate(mapChipField);

				// 敵を再生成
				enemyManager.Generate(placementData, mapChipField);

				// プレイヤーの位置を更新
				player->SetPosition(mapChipField->GetMapChipPositionByIndex(placementData.GetPlayerX(), placementData.GetPlayerY()));

				// ゴールの位置を更新
				goal.SetPosition(mapChipField->GetMapChipPositionByIndex(placementData.GetFlagX(), placementData.GetFlagY()));

				// カメラの範囲と位置を更新
				cameraController->SetMovableAreaByMapSize(mapChipField->GetNumBlockHorizontal(), mapChipField->GetNumBlockVertical());

				cameraController->Reset();
			}
			ImGui::Text("Min: 1 x 1 / Max: 500 x 200");
			ImGui::Separator();

			// マップの拡大・縮小
			ImGui::Spacing();
			ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "MAP ZOOM");
			ImGui::Separator();

			float mapCellSize = mapEditor.GetMapCellSize();

			ImGui::Text("Cell Size");

			ImGui::SetNextItemWidth(-1.0f);

			if (ImGui::SliderFloat("##CellSize", &mapCellSize, 4.0f, 24.0f, "%.1f px")) {
				mapEditor.SetMapCellSize(mapCellSize);
			}

			ImGui::TextDisabled("Min: 4.0 px  /  Max: 24.0 px");

			ImGui::EndChild();

			ImGui::SameLine();

			ImGui::BeginChild("EditorMapArea", ImVec2(0, 0), true);

			ImGui::Separator();

			float cellSize = mapEditor.GetMapCellSize();

			ImGui::Text("MAP SIZE: %u x %u", mapChipField->GetNumBlockHorizontal(), mapChipField->GetNumBlockVertical());

			ImGui::SameLine();

			ImGui::Text("CELL: %.1f px", cellSize);

			ImGui::Separator();

			// 配置物の凡例
			ImGui::Text("OBJECT LEGEND");
			ImGui::Separator();

			// 1段目
			ImGui::ColorButton("##LegendPlayer", ImVec4(50 / 255.0f, 150 / 255.0f, 255 / 255.0f, 1.0f), 0, ImVec2(12, 12));
			ImGui::SameLine();
			ImGui::Text("Player");
			ImGui::SameLine();

			ImGui::ColorButton("##LegendEnemy", ImVec4(255 / 255.0f, 70 / 255.0f, 70 / 255.0f, 1.0f), 0, ImVec2(12, 12));
			ImGui::SameLine();
			ImGui::Text("Enemy");
			ImGui::SameLine();

			ImGui::ColorButton("##LegendGoal", ImVec4(255 / 255.0f, 220 / 255.0f, 0.0f, 1.0f), 0, ImVec2(12, 12));
			ImGui::SameLine();
			ImGui::Text("Goal");

			ImGui::NewLine();

			// 2段目
			ImGui::ColorButton("##LegendTreasure", ImVec4(255 / 255.0f, 180 / 255.0f, 50 / 255.0f, 1.0f), 0, ImVec2(12, 12));
			ImGui::SameLine();
			ImGui::Text("Treasure");
			ImGui::SameLine();

			ImGui::ColorButton("##LegendTrap", ImVec4(180 / 255.0f, 50 / 255.0f, 255 / 255.0f, 1.0f), 0, ImVec2(12, 12));
			ImGui::SameLine();
			ImGui::Text("Trap");
			ImGui::SameLine();

			ImGui::ColorButton("##LegendItem", ImVec4(50 / 255.0f, 255 / 255.0f, 150 / 255.0f, 1.0f), 0, ImVec2(12, 12));
			ImGui::SameLine();
			ImGui::Text("Item");

			ImGui::Separator();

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

			// オブジェクト配置
			if (editorMode == 1) {

				int selectedObjectType = mapEditor.GetSelectedObjectType();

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
			}

			// ブロック再生成が必要か
			static bool needsBlockGenerate = false;

			// マップ編集
			if (editorMode == 0) {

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

								// オブジェクトがあるマスにはブロックを置かない
								if (type == MapChipType::kBlock && placementData.HasAnyObject(x, y)) {
									continue;
								}

								// すでに同じ種類なら変更しない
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

							// オブジェクトがあるマスにはブロックを置かない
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
			}

			// マウスを離したらブロックを一度だけ再生成
			if (needsBlockGenerate && ImGui::IsMouseReleased(0)) {
				blockManager.Generate(mapChipField);
				needsBlockGenerate = false;
			}

			// マップ描画
			ImDrawList* drawList = ImGui::GetWindowDrawList();

			// 現在の編集モードを表示
			if (editorMode == 1) {
				const char* objectNames[] = {"Player", "Enemy", "Goal", "Treasure", "Trap", "Item", "Gate"};

				int selectedType = mapEditor.GetSelectedObjectType();

				ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "PLACING: %s", objectNames[selectedType]);
			} else {
				if (editMapType == 0) {
					ImGui::TextColored(ImVec4(0.7f, 0.8f, 0.9f, 1.0f), "TOOL: EMPTY");
				} else {
					ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "TOOL: BLOCK");
				}
			}

			if (isHovered) {
				ImGui::SameLine();

				ImGui::TextColored(ImVec4(0.4f, 0.9f, 1.0f, 1.0f), "POSITION: X %d / Y %d", mouseX, mouseY);
			}

			ImGui::SetCursorScreenPos(mapStart);

			// マップ描画範囲を制限
			ImVec2 clipMin = ImGui::GetWindowPos();
			ImVec2 clipMax = ImVec2(clipMin.x + ImGui::GetWindowSize().x, clipMin.y + ImGui::GetWindowSize().y);

			drawList->PushClipRect(clipMin, clipMax, true);

			// 現在表示されている範囲を取得
			ImVec2 visibleMin = drawList->GetClipRectMin();
			ImVec2 visibleMax = drawList->GetClipRectMax();

			// 表示範囲に入っているセルの開始位置と終了位置
			int startX = static_cast<int>(std::floor((visibleMin.x - mapStart.x) / cellSize));
			int endX = static_cast<int>(std::ceil((visibleMax.x - mapStart.x) / cellSize));

			int startY = static_cast<int>(std::floor((visibleMin.y - mapStart.y) / cellSize));
			int endY = static_cast<int>(std::ceil((visibleMax.y - mapStart.y) / cellSize));

			// マップの範囲内に制限
			startX = (std::max)(0, startX);
			startY = (std::max)(0, startY);

			endX = (std::min)(static_cast<int>(mapChipField->GetNumBlockHorizontal()), endX);
			endY = (std::min)(static_cast<int>(mapChipField->GetNumBlockVertical()), endY);

			// 表示されているセルだけ描画
			for (int y = startY; y < endY; y++) {

				for (int x = startX; x < endX; x++) {

					ImVec2 p1 = {mapStart.x + x * cellSize, mapStart.y + y * cellSize};
					ImVec2 p2 = {p1.x + cellSize, p1.y + cellSize};

					ImU32 color;

					if (mapChipField->GetMapChipTypeByIndex(x, y) == MapChipType::kBlock) {
						color = IM_COL32(90, 130, 190, 255);
					} else {
						color = IM_COL32(45, 55, 65, 255);
					}

					drawList->AddRectFilled(p1, p2, color);

					// セルの境界線
					drawList->AddRect(p1, p2, IM_COL32(25, 30, 38, 255), 0.0f, 0, 1.0f);
				}
			}

			// マウス位置のマスをハイライト
			if (canEditMap) {
				ImVec2 p1 = {mapStart.x + mouseX * cellSize, mapStart.y + mouseY * cellSize};

				ImVec2 p2 = {p1.x + cellSize, p1.y + cellSize};

				drawList->AddRectFilled(p1, p2, IM_COL32(255, 255, 255, 45));

				drawList->AddRect(p1, p2, IM_COL32(255, 255, 0, 255), 0.0f, 0, 2.0f);
			}

			// 配置物の描画
			for (const StagePlacementData::ObjectPosition& object : placementData.GetObjects()) {

				// 画面外の配置物は描画しない
				if (object.x < startX || object.x >= endX || object.y < startY || object.y >= endY) {
					continue;
				}

				ImVec2 center = {mapStart.x + (object.x + 0.5f) * cellSize, mapStart.y + (object.y + 0.5f) * cellSize};

				ImU32 color = IM_COL32(255, 255, 255, 255);

				switch (object.type) {
				case StageObjectType::Player:
					color = IM_COL32(50, 150, 255, 255);
					break;

				case StageObjectType::Enemy:
					color = IM_COL32(255, 70, 70, 255);
					break;

				case StageObjectType::Goal:
					color = IM_COL32(255, 220, 0, 255);
					break;

				case StageObjectType::Treasure:
					color = IM_COL32(255, 180, 50, 255);
					break;

				case StageObjectType::Trap:
					color = IM_COL32(180, 50, 255, 255);
					break;

				case StageObjectType::Item:
					color = IM_COL32(50, 255, 150, 255);
					break;

				case StageObjectType::Gate:
					color = IM_COL32(180, 200, 220, 255);
					break;
				}

				if (object.type == StageObjectType::Player) {
					drawList->AddCircleFilled(center, cellSize * 0.45f, color);
				} else if (object.type == StageObjectType::Enemy) {
					drawList->AddCircleFilled(center, cellSize * 0.45f, color);
					drawList->AddCircle(center, cellSize * 0.45f, IM_COL32(255, 255, 255, 255), 0, 2.0f);
				} else if (object.type == StageObjectType::Goal) {
					drawList->AddRectFilled(ImVec2(center.x - cellSize * 0.45f, center.y - cellSize * 0.45f), ImVec2(center.x + cellSize * 0.45f, center.y + cellSize * 0.45f), color);
				} else if (object.type == StageObjectType::Gate) {
					ImVec2 p1 = {center.x - cellSize * 0.3f, mapStart.y + object.y * cellSize};
					ImVec2 p2 = {center.x + cellSize * 0.3f, mapStart.y + (object.y + 2) * cellSize};
					drawList->AddRectFilled(p1, p2, color);
				} else {
					drawList->AddCircleFilled(center, cellSize * 0.45f, color);
				}
			}

			// 配置予定オブジェクトのプレビュー
			if (editorMode == 1 && canEditMap) {

				int selectedType = mapEditor.GetSelectedObjectType();

				ImVec2 center = {mapStart.x + (mouseX + 0.5f) * cellSize, mapStart.y + (mouseY + 0.5f) * cellSize};

				ImU32 previewColor = IM_COL32(255, 255, 255, 120);

				switch (static_cast<StageObjectType>(selectedType)) {
				case StageObjectType::Player:
					previewColor = IM_COL32(50, 150, 255, 120);
					break;
				case StageObjectType::Enemy:
					previewColor = IM_COL32(255, 70, 70, 120);
					break;
				case StageObjectType::Goal:
					previewColor = IM_COL32(255, 220, 0, 120);
					break;
				case StageObjectType::Treasure:
					previewColor = IM_COL32(255, 180, 50, 120);
					break;
				case StageObjectType::Trap:
					previewColor = IM_COL32(180, 50, 255, 120);
					break;
				case StageObjectType::Item:
					previewColor = IM_COL32(50, 255, 150, 120);
					break;
				case StageObjectType::Gate:
					previewColor = IM_COL32(180, 200, 220, 120);
					break;
				}

				bool canPlaceObject = mapChipField->GetMapChipTypeByIndex(mouseX, mouseY) == MapChipType::kBlank && !placementData.HasAnyObject(mouseX, mouseY);

				if (static_cast<StageObjectType>(selectedType) == StageObjectType::Gate) {
					canPlaceObject = canPlaceObject && mouseY + 1 < static_cast<int>(mapChipField->GetNumBlockVertical()) &&
					                 mapChipField->GetMapChipTypeByIndex(mouseX, mouseY + 1) == MapChipType::kBlank && !placementData.HasAnyObject(mouseX, mouseY + 1);
				}

				// 配置できない場所は赤色にする
				if (!canPlaceObject) {
					previewColor = IM_COL32(255, 50, 50, 150);
				}

				if (static_cast<StageObjectType>(selectedType) == StageObjectType::Goal) {

					drawList->AddRectFilled(ImVec2(center.x - cellSize * 0.45f, center.y - cellSize * 0.45f), ImVec2(center.x + cellSize * 0.45f, center.y + cellSize * 0.45f), previewColor);

				} else if (static_cast<StageObjectType>(selectedType) == StageObjectType::Enemy) {

					drawList->AddCircleFilled(center, cellSize * 0.45f, previewColor);
					drawList->AddCircle(center, cellSize * 0.45f, IM_COL32(255, 255, 255, 180), 0, 2.0f);

				} else if (static_cast<StageObjectType>(selectedType) == StageObjectType::Gate) {

					ImVec2 p1 = {center.x - cellSize * 0.3f, mapStart.y + mouseY * cellSize};

					ImVec2 p2 = {center.x + cellSize * 0.3f, mapStart.y + (mouseY + 2) * cellSize};

					drawList->AddRectFilled(p1, p2, previewColor);

				} else {

					drawList->AddCircleFilled(center, cellSize * 0.45f, previewColor);
				}
			}

			// 範囲選択中の枠
			if (mapEditor.IsSelectingMapRange()) {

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

				ImVec2 p1 = {mapStart.x + minX * cellSize, mapStart.y + minY * cellSize};
				ImVec2 p2 = {mapStart.x + (maxX + 1) * cellSize, mapStart.y + (maxY + 1) * cellSize};

				int selectedWidth = maxX - minX + 1;
				int selectedHeight = maxY - minY + 1;

				char selectionText[64];
				sprintf_s(selectionText, "SELECTED: %d x %d", selectedWidth, selectedHeight);

				drawList->AddText(ImVec2(p1.x, p1.y - 18.0f), IM_COL32(255, 220, 0, 255), selectionText);

				drawList->AddRectFilled(p1, p2, IM_COL32(50, 150, 255, 55));

				drawList->AddRect(p1, p2, IM_COL32(50, 180, 255, 255), 0.0f, 0, 3.0f);
			}

			drawList->PopClipRect();

			ImGui::EndChild();

			// 保存メッセージ
			mapEditor.UpdateSaveMessageTimer();

			static bool saveFailed = false;

			static float saveFailedTimer = 0.0f;

			if (saveFailedTimer > 0.0f) {
				saveFailedTimer -= ImGui::GetIO().DeltaTime;
			} else {
				saveFailed = false;
			}

			if (ImGui::Button("Save", ImVec2(-1.0f, 40.0f))) {

				// マップを保存
				bool mapSaved = false;

				if (stageNumber == 1) {
					mapSaved = mapChipField->SaveMapChipCsv("Resources/blocks.csv");
				} else if (stageNumber == 2) {
					mapSaved = mapChipField->SaveMapChipCsv("Resources/blocks2.csv");
				} else {
					mapSaved = mapChipField->SaveMapChipCsv("Resources/blocks3.csv");
				}

				// 配置データを保存
				bool placementSaved = dataSaver.Save(stageNumber, placementData);

				// 両方成功した場合だけ成功表示
				saveFailed = !mapSaved || !placementSaved;

				if (!saveFailed) {
					mapEditor.StartSaveMessageTimer();
				} else {
					saveFailedTimer = 3.0f;
				}
			}

			if (mapEditor.IsSaveMessageVisible()) {
				ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.3f, 1.0f), "Saved!");
			}

			if (saveFailed) {
				ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), "Save Failed!");
			}

			ImGui::EndChild();

			// Map Editorタブを終了
			ImGui::EndTabItem();
		}

		// Player Debugタブ
		if (ImGui::BeginTabItem("Player Debug")) {

			ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

			if (player != nullptr) {
				if (player->DrawDebugGui()) {
					changed = true;
				}
			}

			ImGui::EndTabItem();
		}

		// Enemy Debugタブ
		if (ImGui::BeginTabItem("Enemy Debug")) {

			ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

			enemyManager.DrawDebugGui();

			ImGui::EndTabItem();
		}

		// Combat Debugタブ
		if (ImGui::BeginTabItem("Combat Debug")) {

			ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

			ImGui::Text("COMBAT PARAMETERS");
			ImGui::Separator();

			if (player != nullptr) {

				// 接触ダメージ
				ImGui::Spacing();
				ImGui::Text("CONTACT DAMAGE");

				int contactDamage = player->GetContactDamage();

				ImGui::SetNextItemWidth(500.0f);

				if (ImGui::SliderInt("Contact Damage", &contactDamage, 0, 50)) {
					player->SetContactDamage(contactDamage);
					changed = true;
				}

				ImGui::SameLine();

				if (ImGui::Button("Reset##ContactDamage")) {
					player->SetContactDamage(20);
					changed = true;
				}

				ImGui::Separator();

				// プレイヤーの攻撃ダメージ
				ImGui::Spacing();
				ImGui::Text("PLAYER ATTACK DAMAGE");

				int attackDamage = player->GetPlayerAttackDamage();

				ImGui::SetNextItemWidth(500.0f);

				if (ImGui::SliderInt("Player Attack Damage", &attackDamage, 0, 10)) {
					player->SetPlayerAttackDamage(attackDamage);
					changed = true;
				}

				ImGui::SameLine();

				if (ImGui::Button("Reset##PlayerAttackDamage")) {
					player->SetPlayerAttackDamage(1);
					changed = true;
				}

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();

				// 全パラメータを初期値に戻す
				if (ImGui::Button("Reset All", ImVec2(-1.0f, 35.0f))) {
					player->SetContactDamage(20);
					player->SetPlayerAttackDamage(1);
					changed = true;
				}
			}

			ImGui::EndTabItem();
		}

		// Goal Debugタブ
		if (ImGui::BeginTabItem("Goal Debug")) {

			ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

			ImGui::Text("Goal Parameters");

			ImGui::SameLine();

			if (ImGui::Button("Reset All##Goal")) {
				goal.ResetParameters();
			}

			// ポール
			if (ImGui::CollapsingHeader("Pole", ImGuiTreeNodeFlags_DefaultOpen)) {

				float poleWidth = goal.GetPoleWidth();
				if (ImGui::SliderFloat("Pole Width", &poleWidth, 0.05f, 2.0f)) {
					goal.SetPoleWidth(poleWidth);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##PoleWidth")) {
					goal.SetPoleWidth(0.15f);
				}

				float poleHeight = goal.GetPoleHeight();
				if (ImGui::SliderFloat("Pole Height", &poleHeight, 0.1f, 10.0f)) {
					goal.SetPoleHeight(poleHeight);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##PoleHeight")) {
					goal.SetPoleHeight(4.0f);
				}

				float poleDepth = goal.GetPoleDepth();
				if (ImGui::SliderFloat("Pole Depth", &poleDepth, 0.05f, 2.0f)) {
					goal.SetPoleDepth(poleDepth);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##PoleDepth")) {
					goal.SetPoleDepth(0.15f);
				}

				float poleOffsetY = goal.GetPoleOffsetY();
				if (ImGui::SliderFloat("Pole Offset Y", &poleOffsetY, -5.0f, 5.0f)) {
					goal.SetPoleOffsetY(poleOffsetY);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##PoleOffsetY")) {
					goal.SetPoleOffsetY(1.0f);
				}
			}

			// 旗
			if (ImGui::CollapsingHeader("Flag", ImGuiTreeNodeFlags_DefaultOpen)) {

				float flagWidth = goal.GetFlagWidth();
				if (ImGui::SliderFloat("Flag Width", &flagWidth, 0.05f, 3.0f)) {
					goal.SetFlagWidth(flagWidth);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##FlagWidth")) {
					goal.SetFlagWidth(0.8f);
				}

				float flagHeight = goal.GetFlagHeight();
				if (ImGui::SliderFloat("Flag Height", &flagHeight, 0.05f, 3.0f)) {
					goal.SetFlagHeight(flagHeight);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##FlagHeight")) {
					goal.SetFlagHeight(0.5f);
				}

				float flagDepth = goal.GetFlagDepth();
				if (ImGui::SliderFloat("Flag Depth", &flagDepth, 0.05f, 2.0f)) {
					goal.SetFlagDepth(flagDepth);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##FlagDepth")) {
					goal.SetFlagDepth(0.1f);
				}

				float flagOffsetX = goal.GetFlagOffsetX();
				if (ImGui::SliderFloat("Flag Offset X", &flagOffsetX, -3.0f, 3.0f)) {
					goal.SetFlagOffsetX(flagOffsetX);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##FlagOffsetX")) {
					goal.SetFlagOffsetX(0.4f);
				}

				float flagOffsetY = goal.GetFlagOffsetY();
				if (ImGui::SliderFloat("Flag Offset Y", &flagOffsetY, -3.0f, 6.0f)) {
					goal.SetFlagOffsetY(flagOffsetY);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##FlagOffsetY")) {
					goal.SetFlagOffsetY(2.8f);
				}
			}

			// ゴール判定範囲
			if (ImGui::CollapsingHeader("Goal Range", ImGuiTreeNodeFlags_DefaultOpen)) {

				float rangeWidth = goal.GetRangeWidth();
				if (ImGui::SliderFloat("Range Width", &rangeWidth, 0.1f, 5.0f)) {
					goal.SetRangeWidth(rangeWidth);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##RangeWidth")) {
					goal.SetRangeWidth(1.0f);
				}

				float rangeUp = goal.GetRangeUp();
				if (ImGui::SliderFloat("Range Up", &rangeUp, 0.1f, 10.0f)) {
					goal.SetRangeUp(rangeUp);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##RangeUp")) {
					goal.SetRangeUp(3.0f);
				}

				float rangeDown = goal.GetRangeDown();
				if (ImGui::SliderFloat("Range Down", &rangeDown, 0.1f, 5.0f)) {
					goal.SetRangeDown(rangeDown);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##RangeDown")) {
					goal.SetRangeDown(1.0f);
				}
			}

			ImGui::EndTabItem();
		}

		// Camera Debugタブ
		if (ImGui::BeginTabItem("Camera Debug")) {

			ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

			ImGui::Text("Camera Parameters");

			ImGui::SameLine();

			if (ImGui::Button("Reset All##Camera")) {
				cameraController->ResetParameters();
			}

			// 追従オフセット
			if (ImGui::CollapsingHeader("Target Offset", ImGuiTreeNodeFlags_DefaultOpen)) {

				Vector3 offset = cameraController->GetTargetOffset();

				if (ImGui::SliderFloat("Offset X", &offset.x, -30.0f, 30.0f)) {
					cameraController->SetTargetOffset(offset);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##OffsetX")) {
					offset.x = 0.0f;
					cameraController->SetTargetOffset(offset);
				}

				if (ImGui::SliderFloat("Offset Y", &offset.y, -30.0f, 30.0f)) {
					cameraController->SetTargetOffset(offset);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##OffsetY")) {
					offset.y = 0.0f;
					cameraController->SetTargetOffset(offset);
				}

				if (ImGui::SliderFloat("Offset Z", &offset.z, -50.0f, -1.0f)) {
					cameraController->SetTargetOffset(offset);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##OffsetZ")) {
					offset.z = -15.0f;
					cameraController->SetTargetOffset(offset);
				}
			}

			// 追従性能
			if (ImGui::CollapsingHeader("Follow Settings", ImGuiTreeNodeFlags_DefaultOpen)) {

				float interpolation = cameraController->GetInterpolationRate();

				if (ImGui::SliderFloat("Interpolation Rate", &interpolation, 0.01f, 1.0f)) {
					cameraController->SetInterpolationRate(interpolation);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##Interpolation")) {
					cameraController->SetInterpolationRate(0.1f);
				}

				float velocityBias = cameraController->GetVelocityBias();

				if (ImGui::SliderFloat("Velocity Bias", &velocityBias, 0.0f, 20.0f)) {
					cameraController->SetVelocityBias(velocityBias);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##VelocityBias")) {
					cameraController->SetVelocityBias(5.0f);
				}
			}

			// カメラ移動範囲
			if (ImGui::CollapsingHeader("Movable Area", ImGuiTreeNodeFlags_DefaultOpen)) {

				CameraController::Rect area = cameraController->GetMovableArea();

				if (ImGui::SliderFloat("Area Left", &area.left, -100.0f, 100.0f)) {
					cameraController->SetMovableArea(area);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##AreaLeft")) {
					area.left = 0.0f;
					cameraController->SetMovableArea(area);
				}

				if (ImGui::SliderFloat("Area Right", &area.right, -100.0f, 500.0f)) {
					cameraController->SetMovableArea(area);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##AreaRight")) {
					area.right = 100.0f;
					cameraController->SetMovableArea(area);
				}

				if (ImGui::SliderFloat("Area Bottom", &area.bottom, -100.0f, 100.0f)) {
					cameraController->SetMovableArea(area);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##AreaBottom")) {
					area.bottom = 0.0f;
					cameraController->SetMovableArea(area);
				}

				if (ImGui::SliderFloat("Area Top", &area.top, -100.0f, 200.0f)) {
					cameraController->SetMovableArea(area);
				}
				ImGui::SameLine();
				if (ImGui::Button("Reset##AreaTop")) {
					area.top = 20.0f;
					cameraController->SetMovableArea(area);
				}
			}

			// プレイヤーの画面内移動許容範囲
			if (ImGui::CollapsingHeader("Target Margin", ImGuiTreeNodeFlags_DefaultOpen)) {

				CameraController::Rect margin = CameraController::GetTargetMargin();

				ImGui::Text("Default values are fixed.");

				ImGui::Text("Left: %.2f", margin.left);
				ImGui::Text("Right: %.2f", margin.right);
				ImGui::Text("Bottom: %.2f", margin.bottom);
				ImGui::Text("Top: %.2f", margin.top);
			}

			ImGui::EndTabItem();
		}

		// GameStart Effect Debugタブ
		if (ImGui::BeginTabItem("GameStart Debug")) {

			ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

			ImGui::Text("GAME START EFFECT PARAMETERS");
			ImGui::Separator();

			int stagePreviewFrame = gameStartEffect.GetStagePreviewFrame();
			if (ImGui::SliderInt("Stage Preview Frame", &stagePreviewFrame, 0, 300)) {
				gameStartEffect.SetStagePreviewFrame(stagePreviewFrame);
			}

			int countdownFrame = gameStartEffect.GetCountdownFrame();
			if (ImGui::SliderInt("Countdown Frame", &countdownFrame, 3, 300)) {
				gameStartEffect.SetCountdownFrame(countdownFrame);
			}

			int goFrame = gameStartEffect.GetGoFrame();
			if (ImGui::SliderInt("GO Frame", &goFrame, 1, 120)) {
				gameStartEffect.SetGoFrame(goFrame);
			}

			ImGui::Separator();

			if (ImGui::Button("Reset Parameters", ImVec2(-1.0f, 35.0f))) {
				gameStartEffect.ResetParameters();
			}

			ImGui::EndTabItem();
		}

		// GameOver Effect Debugタブ
		if (ImGui::BeginTabItem("GameOver Debug")) {

			ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

			ImGui::Text("GAME OVER EFFECT PARAMETERS");
			ImGui::Separator();

			ImGui::Text("Duration");

			int gameOverFrame = gameOverEffect.GetGameOverFrame();
			if (ImGui::SliderInt("GameOver Frame", &gameOverFrame, 2, 300)) {
				gameOverEffect.SetGameOverFrame(gameOverFrame);
			}

			int flashFrame = gameOverEffect.GetFlashFrame();
			if (ImGui::SliderInt("Flash Frame", &flashFrame, 1, gameOverFrame - 1)) {
				gameOverEffect.SetFlashFrame(flashFrame);
			}

			ImGui::Separator();
			ImGui::Text("Camera Zoom");

			int zoomFrame = gameOverEffect.GetZoomFrame();
			if (ImGui::SliderInt("Zoom Frame", &zoomFrame, 1, 120)) {
				gameOverEffect.SetZoomFrame(zoomFrame);
			}

			float zoomAmount = gameOverEffect.GetZoomAmount();
			if (ImGui::SliderFloat("Zoom Amount", &zoomAmount, 0.0f, 0.8f)) {
				gameOverEffect.SetZoomAmount(zoomAmount);
			}

			ImGui::Separator();
			ImGui::Text("Red Flash");

			float flashAlpha = gameOverEffect.GetFlashAlpha();
			if (ImGui::SliderFloat("Flash Alpha", &flashAlpha, 0.0f, 1.0f)) {
				gameOverEffect.SetFlashAlpha(flashAlpha);
			}

			ImGui::Separator();

			if (ImGui::Button("Reset Parameters", ImVec2(-1.0f, 35.0f))) {
				gameOverEffect.ResetParameters();
			}

			ImGui::EndTabItem();
		}

		// GameClear Effect Debugタブ
		if (ImGui::BeginTabItem("GameClear Debug")) {

			ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

			ImGui::Text("GAME CLEAR EFFECT PARAMETERS");
			ImGui::Separator();

			int gameClearFrame = gameClearEffect.GetGameClearFrame();
			if (ImGui::SliderInt("GameClear Frame", &gameClearFrame, 1, 300)) {
				gameClearEffect.SetGameClearFrame(gameClearFrame);
			}

			ImGui::Separator();
			ImGui::Text("White Flash");

			int flashFrame = gameClearEffect.GetFlashFrame();
			if (ImGui::SliderInt("Flash Frame", &flashFrame, 1, gameClearFrame)) {
				gameClearEffect.SetFlashFrame(flashFrame);
			}

			float flashAlpha = gameClearEffect.GetFlashAlpha();
			if (ImGui::SliderFloat("Flash Alpha", &flashAlpha, 0.0f, 1.0f)) {
				gameClearEffect.SetFlashAlpha(flashAlpha);
			}

			ImGui::Separator();

			if (ImGui::Button("Reset Parameters", ImVec2(-1.0f, 35.0f))) {
				gameClearEffect.ResetParameters();
			}

			ImGui::EndTabItem();
		}

				// HpBar Debugタブ
		if (ImGui::BeginTabItem("HpBar Debug")) {

			ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

			ImGui::Text("HP BAR PARAMETERS");
			ImGui::Separator();

			Vector2 position = hpBar.GetPosition();
			Vector2 size = hpBar.GetSize();

			ImGui::Text("Position");

			if (ImGui::SliderFloat("Position X", &position.x, 0.0f, 1280.0f)) {
				hpBar.SetPosition(position);
			}

			if (ImGui::SliderFloat("Position Y", &position.y, 0.0f, 720.0f)) {
				hpBar.SetPosition(position);
			}

			ImGui::Separator();
			ImGui::Text("Size");

			if (ImGui::SliderFloat("Width", &size.x, 1.0f, 500.0f)) {
				hpBar.SetSize(size);
			}

			if (ImGui::SliderFloat("Height", &size.y, 1.0f, 100.0f)) {
				hpBar.SetSize(size);
			}

			ImGui::Separator();

			if (ImGui::Button("Reset Parameters", ImVec2(-1.0f, 35.0f))) {
				hpBar.ResetParameters();
			}

			ImGui::EndTabItem();
		}

		// Particle Debugタブ
		if (ImGui::BeginTabItem("Particle Debug")) {

			ImGui::SetWindowSize(ImVec2(760, 720), ImGuiCond_Always);

			ImGui::Text("ATTACK PARTICLE PARAMETERS");
			ImGui::Separator();

			auto& attack = collisionManager.GetAttackSettings();

			ImGui::SliderInt("Attack Count", &attack.count, 1, 50);
			ImGui::SliderFloat("Attack Min Speed", &attack.minSpeed, 0.01f, 0.5f);
			ImGui::SliderFloat("Attack Max Speed", &attack.maxSpeed, 0.01f, 0.5f);
			ImGui::SliderFloat("Attack Min Scale", &attack.minScale, 0.01f, 0.5f);
			ImGui::SliderFloat("Attack Max Scale", &attack.maxScale, 0.01f, 0.8f);
			ImGui::SliderInt("Attack Min Life", &attack.minLifeTime, 1, 120);
			ImGui::SliderInt("Attack Max Life", &attack.maxLifeTime, 1, 120);
			ImGui::SliderFloat("Attack Acceleration", &attack.accelerationRate, 0.0f, 0.1f);
			ImGui::SliderFloat("Attack Rotation X", &attack.rotationSpeedX, 0.0f, 1.0f);
			ImGui::SliderFloat("Attack Rotation Y", &attack.rotationSpeedY, 0.0f, 1.0f);
			ImGui::SliderFloat("Attack Rotation Z", &attack.rotationSpeedZ, 0.0f, 1.0f);

			// 最小値と最大値の逆転を防止
			if (attack.maxSpeed < attack.minSpeed) {
				attack.maxSpeed = attack.minSpeed;
			}

			if (attack.maxScale < attack.minScale) {
				attack.maxScale = attack.minScale;
			}

			if (attack.maxLifeTime < attack.minLifeTime) {
				attack.maxLifeTime = attack.minLifeTime;
			}

			if (ImGui::Button("Reset Attack Parameters", ImVec2(-1.0f, 30.0f))) {
				attack.count = 12;
				attack.minSpeed = 0.08f;
				attack.maxSpeed = 0.18f;
				attack.minScale = 0.12f;
				attack.maxScale = 0.245f;
				attack.minLifeTime = 30;
				attack.maxLifeTime = 45;
				attack.accelerationRate = 0.02f;
				attack.rotationSpeedX = 0.1f;
				attack.rotationSpeedY = 0.2f;
				attack.rotationSpeedZ = 0.15f;
			}

			ImGui::Spacing();
			ImGui::Separator();

			ImGui::Text("DEATH PARTICLE PARAMETERS");
			ImGui::Separator();

			auto& death = collisionManager.GetDeathSettings();

			ImGui::SliderInt("Death Count", &death.count, 1, 100);
			ImGui::SliderFloat("Death Min Speed", &death.minSpeed, 0.01f, 0.5f);
			ImGui::SliderFloat("Death Max Speed", &death.maxSpeed, 0.01f, 0.5f);
			ImGui::SliderFloat("Death Min Scale", &death.minScale, 0.01f, 0.5f);
			ImGui::SliderFloat("Death Max Scale", &death.maxScale, 0.01f, 0.8f);
			ImGui::SliderInt("Death Life", &death.lifeTime, 1, 120);
			ImGui::SliderFloat("Death Acceleration", &death.accelerationRate, 0.0f, 0.1f);
			ImGui::SliderFloat("Death Upward Acceleration", &death.upwardAcceleration, 0.0f, 0.005f);
			ImGui::SliderFloat("Death Rotation Speed", &death.rotationSpeed, 0.0f, 5.0f);

			// 最小値と最大値の逆転を防止
			if (death.maxSpeed < death.minSpeed) {
				death.maxSpeed = death.minSpeed;
			}

			if (death.maxScale < death.minScale) {
				death.maxScale = death.minScale;
			}

			if (ImGui::Button("Reset Death Parameters", ImVec2(-1.0f, 30.0f))) {
				death.count = 45;
				death.minSpeed = 0.06f;
				death.maxSpeed = 0.16f;
				death.minScale = 0.10f;
				death.maxScale = 0.385f;
				death.lifeTime = 45;
				death.accelerationRate = 0.015f;
				death.upwardAcceleration = 0.0003f;
				death.rotationSpeed = 1.0f;
			}

			ImGui::EndTabItem();
		}

		// タブ全体を終了
		ImGui::EndTabBar();
	}

	// ウィンドウを終了
	ImGui::End();

	return changed;
}

#endif