#include "MapChipField.h"
#include "MapEditor.h"
#include "MapEditorController.h"
#include "StagePlacementData.h"
#include "StageObjectTypeData.h"

#ifdef USE_IMGUI
#include <algorithm>
#include <cmath>
#include <imgui.h>

using namespace KamataEngine;

// オブジェクトの描画関数
using ObjectDrawFunction = void (*)(ImDrawList*, ImVec2, float, float, int, ImU32);

// 円形描画
void DrawObjectCircle(ImDrawList* drawList, ImVec2 center, float cellSize, float, int, ImU32 color) { drawList->AddCircleFilled(center, cellSize * 0.45f, color); }

// 敵の描画
void DrawObjectEnemy(ImDrawList* drawList, ImVec2 center, float cellSize, float mapStartY, int objectY, ImU32 color) {
	DrawObjectCircle(drawList, center, cellSize, mapStartY, objectY, color);
	drawList->AddCircle(center, cellSize * 0.45f, IM_COL32(255, 255, 255, 255), 0, 2.0f);
}

// ゴールの描画
void DrawObjectGoal(ImDrawList* drawList, ImVec2 center, float cellSize, float, int, ImU32 color) {
	drawList->AddRectFilled(ImVec2(center.x - cellSize * 0.45f, center.y - cellSize * 0.45f), ImVec2(center.x + cellSize * 0.45f, center.y + cellSize * 0.45f), color);
}

// ゲートの描画
void DrawObjectGate(ImDrawList* drawList, ImVec2 center, float cellSize, float mapStartY, int objectY, ImU32 color) {
	ImVec2 p1 = {center.x - cellSize * 0.3f, mapStartY + objectY * cellSize};
	ImVec2 p2 = {center.x + cellSize * 0.3f, mapStartY + (objectY + 2) * cellSize};

	drawList->AddRectFilled(p1, p2, color);
}

// オブジェクトの種類と描画関数の対応表
struct ObjectDrawData {
	StageObjectType type;
	ObjectDrawFunction drawFunction;
};

constexpr ObjectDrawData kObjectDrawTable[] = {
    {StageObjectType::Player,   DrawObjectCircle},
    {StageObjectType::Enemy,    DrawObjectEnemy },
    {StageObjectType::Goal,     DrawObjectGoal  },
    {StageObjectType::Treasure, DrawObjectCircle},
    {StageObjectType::Trap,     DrawObjectCircle},
    {StageObjectType::Item,     DrawObjectCircle},
    {StageObjectType::Gate,     DrawObjectGate  },
};

// オブジェクトの種類から描画関数を取得
ObjectDrawFunction GetObjectDrawFunction(StageObjectType type) {

	for (const ObjectDrawData& data : kObjectDrawTable) {
		if (data.type == type) {
			return data.drawFunction;
		}
	}

	return DrawObjectCircle;
}

// オブジェクトの描画色を取得
ImU32 GetObjectDrawColor(StageObjectType type, int alpha) {

	const StageObjectTypeData* data = GetStageObjectTypeData(type);

	if (data == nullptr) {
		return IM_COL32(255, 255, 255, alpha);
	}

	return IM_COL32(data->red, data->green, data->blue, alpha);
}

// マップチップの種類と描画色の対応表
struct MapChipDrawData {
	MapChipType type;
	ImU32 color;
};

constexpr MapChipDrawData kMapChipDrawTable[] = {
    {MapChipType::kBlock, IM_COL32(90, 130, 190, 255)},
    {MapChipType::kBlank, IM_COL32(45, 55,  65,  255)},
};

// マップチップの描画色を取得
ImU32 GetMapChipDrawColor(MapChipType type) {

	for (const MapChipDrawData& data : kMapChipDrawTable) {
		if (data.type == type) {
			return data.color;
		}
	}

	return IM_COL32(45, 55, 65, 255);
}

void MapEditorController::DrawMap(
    MapEditor& mapEditor, StagePlacementData& placementData, MapChipField* mapChipField, int editorMode, int editMapType, bool canEditMap, bool isHovered, int mouseX, int mouseY, float cellSize,
    ImVec2 mapStart) {

	// マップ描画
	ImDrawList* drawList = ImGui::GetWindowDrawList();

	// セルの中心座標を取得
	auto GetCellCenter = [&](int x, int y) -> ImVec2 { return {mapStart.x + (x + 0.5f) * cellSize, mapStart.y + (y + 0.5f) * cellSize}; };

	// セルの左上座標を取得
	auto GetCellPosition = [&](int x, int y) -> ImVec2 { return {mapStart.x + x * cellSize, mapStart.y + y * cellSize}; };

	// 現在の編集モードを表示
	if (editorMode == 1) {
		int selectedType = mapEditor.GetSelectedObjectType();

		int objectTypeCount = kStageObjectTypeCount;

		const char* objectName = "Unknown";

		if (selectedType >= 0 && selectedType < objectTypeCount) {
			objectName = kStageObjectTypeDatas[selectedType].name;
		}

		ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "PLACING: %s", objectName);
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

			ImVec2 p1 = GetCellPosition(x, y);
			ImVec2 p2 = {p1.x + cellSize, p1.y + cellSize};

			MapChipType chipType = mapChipField->GetMapChipTypeByIndex(x, y);

			ImU32 color = GetMapChipDrawColor(chipType);

			drawList->AddRectFilled(p1, p2, color);

			// セルの境界線
			drawList->AddRect(p1, p2, IM_COL32(25, 30, 38, 255), 0.0f, 0, 1.0f);
		}
	}

	// マウス位置のマスをハイライト
	if (canEditMap) {
		ImVec2 p1 = GetCellPosition(mouseX, mouseY);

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

		ImVec2 center = GetCellCenter(object.x, object.y);

		ImU32 color = GetObjectDrawColor(object.type, 255);

		// 描画関数を取得
		ObjectDrawFunction drawFunction = GetObjectDrawFunction(object.type);

		// 描画
		drawFunction(drawList, center, cellSize, mapStart.y, object.y, color);
	}

	// 配置予定オブジェクトのプレビュー
	if (editorMode == 1 && canEditMap) {

		int selectedType = mapEditor.GetSelectedObjectType();

		ImVec2 center = GetCellCenter(mouseX, mouseY);

		StageObjectType selectedObjectType = static_cast<StageObjectType>(selectedType);

		ImU32 previewColor = GetObjectDrawColor(selectedObjectType, 120);

		bool canPlaceObject = CanPlaceObject(selectedType, mouseX, mouseY, placementData, mapChipField);

		// 配置できない場所は赤色にする
		if (!canPlaceObject) {
			previewColor = IM_COL32(255, 50, 50, 150);
		}

		// 描画関数を取得
		ObjectDrawFunction drawFunction = GetObjectDrawFunction(selectedObjectType);

		// プレビューを描画
		drawFunction(drawList, center, cellSize, mapStart.y, mouseY, previewColor);
	}

	// 範囲選択中の枠
	if (mapEditor.IsSelectingMapRange()) {

		const auto bounds = mapEditor.GetRangeBounds();

		int minX = bounds.minX;
		int maxX = bounds.maxX;
		int minY = bounds.minY;
		int maxY = bounds.maxY;

		ImVec2 p1 = GetCellPosition(minX, minY);
		ImVec2 p2 = GetCellPosition(maxX + 1, maxY + 1);

		int selectedWidth = maxX - minX + 1;
		int selectedHeight = maxY - minY + 1;

		char selectionText[64];
		sprintf_s(selectionText, "SELECTED: %d x %d", selectedWidth, selectedHeight);

		drawList->AddText(ImVec2(p1.x, p1.y - 18.0f), IM_COL32(255, 220, 0, 255), selectionText);

		drawList->AddRectFilled(p1, p2, IM_COL32(50, 150, 255, 55));
			
		drawList->AddRect(p1, p2, IM_COL32(50, 180, 255, 255), 0.0f, 0, 3.0f);
	}

	drawList->PopClipRect();
}

#endif