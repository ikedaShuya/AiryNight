#include "ClearSceneLayout.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif

#include <cstdio>
#include <fstream>
#include <algorithm>
#include <utility>

// 保存・読み込みで使用するレイアウト項目を順番に処理する
template<typename Layout, typename Operation> void ProcessLayoutItems(Layout& layout, Operation&& process) {

	process(&layout.clearTitleScale_, 1);

	process(layout.panelPosition_, 2);
	process(layout.panelSize_, 2);

	process(layout.resultStagePosition_, 2);
	process(layout.resultStageSize_, 2);
	process(layout.stageNumberPosition_, 2);
	process(layout.stageNumberSize_, 2);

	process(layout.resultTimePosition_, 2);
	process(layout.resultTimeSize_, 2);

	for (auto& position : layout.timePosition_) {
		process(position, 2);
	}

	process(layout.timeSize_, 2);
	process(layout.colonPosition_, 2);
	process(layout.colonPosition2_, 2);
	process(layout.colonSize_, 2);

	process(layout.resultDefeatedPosition_, 2);
	process(layout.resultDefeatedSize_, 2);

	for (auto& position : layout.defeatedPosition_) {
		process(position, 2);
	}

	process(layout.defeatedSize_, 2);
	process(layout.pressSpacePosition_, 2);
	process(layout.pressSpaceSize_, 2);
}

template<typename Operation> void ClearSceneLayout::ProcessLayout(Operation&& process) { ProcessLayoutItems(*this, std::forward<Operation>(process)); }

template<typename Operation> void ClearSceneLayout::ProcessLayout(Operation&& process) const { ProcessLayoutItems(*this, std::forward<Operation>(process)); }

// レイアウトの初期値データ
struct LayoutDefaultData {
	float* target;
	size_t count;
	float values[2];
};

// レイアウトをファイルに保存
void ClearSceneLayout::Save() const {

	std::ofstream file("ClearSceneLayout.txt");

	if (!file.is_open()) {
		return;
	}

	ProcessLayout([&file](const float* values, int count) {
		for (int i = 0; i < count; i++) {
			file << values[i] << '\n';
		}
	});
}

// 保存したレイアウトを読み込む
void ClearSceneLayout::Load() {

	std::ifstream file("ClearSceneLayout.txt");

	if (!file.is_open()) {
		return;
	}

	ProcessLayout([&file](float* values, int count) {
		for (int i = 0; i < count; i++) {
			file >> values[i];
		}
	});
}

// レイアウトを初期状態に戻す
void ClearSceneLayout::Reset() {

	const LayoutDefaultData defaults[] = {
	    {&clearTitleScale_,       1, {5.0f}          },

	    {panelPosition_,          2, {390.0f, 300.0f}},
	    {panelSize_,              2, {500.0f, 320.0f}},

	    {resultStagePosition_,    2, {400.0f, 100.0f}},
	    {resultStageSize_,        2, {160.0f, 40.0f} },

	    {stageNumberPosition_,    2, {590.0f, 80.0f} },
	    {stageNumberSize_,        2, {100.0f, 100.0f}},

	    {resultTimePosition_,     2, {540.0f, 390.0f}},
	    {resultTimeSize_,         2, {200.0f, 50.0f} },

	    {timePosition_[0],        2, {480.0f, 455.0f}},
	    {timePosition_[1],        2, {550.0f, 455.0f}},
	    {timePosition_[2],        2, {680.0f, 455.0f}},
	    {timePosition_[3],        2, {750.0f, 455.0f}},
	    {timeSize_,               2, {60.0f, 80.0f}  },

	    {colonPosition_,          2, {625.0f, 480.0f}},
	    {colonPosition2_,         2, {625.0f, 505.0f}},
	    {colonSize_,              2, {8.0f, 8.0f}    },

	    {resultDefeatedPosition_, 2, {480.0f, 545.0f}},
	    {resultDefeatedSize_,     2, {320.0f, 40.0f} },

	    {defeatedPosition_[0],    2, {570.0f, 590.0f}},
	    {defeatedPosition_[1],    2, {640.0f, 590.0f}},
	    {defeatedSize_,           2, {50.0f, 50.0f}  },

	    {pressSpacePosition_,     2, {448.0f, 620.0f}},
	    {pressSpaceSize_,         2, {384.0f, 60.0f} },
	};

	for (const LayoutDefaultData& data : defaults) {
		std::copy_n(data.values, data.count, data.target);
	}
}

#ifdef USE_IMGUI

// レイアウト項目を編集する
void EditLayoutItem(const char* label, float* value) { ImGui::DragFloat2(label, value, 1.0f); }

// 数字の表示位置を編集する
void EditDigitPosition(const char* label, float* position) { ImGui::DragFloat2(label, position, 1.0f); }

#endif

// ImGuiでレイアウトを編集
void ClearSceneLayout::EditWithImGui() {

#ifdef USE_IMGUI

	// 編集項目データ
	struct LayoutEditData {
		const char* label;
		float* value;
	};

	// 編集グループデータ
	struct LayoutGroupData {
		const char* name;
		LayoutEditData* items;
		int itemCount;

		float (*digitPositions)[2];
		int digitCount;
		const char* digitLabel;

		ImGuiTreeNodeFlags flags;
	};

	// パネル
	LayoutEditData panelItems[] = {
	    {"Panel Position", panelPosition_},
	    {"Panel Size",     panelSize_    },
	};

	// ステージ
	LayoutEditData stageItems[] = {
	    {"Stage Text Position",   resultStagePosition_},
	    {"Stage Text Size",       resultStageSize_    },
	    {"Stage Number Position", stageNumberPosition_},
	    {"Stage Number Size",     stageNumberSize_    },
	};

	// クリアタイム
	LayoutEditData timeItems[] = {
	    {"Time Text Position",    resultTimePosition_},
        {"Time Text Size",        resultTimeSize_    },
        {"Time Digit Size",       timeSize_          },
	    {"Colon Position",        colonPosition_     },
        {"Colon Second Position", colonPosition2_    },
        {"Colon Size",            colonSize_         },
	};

	// 敵撃破数
	LayoutEditData defeatedItems[] = {
	    {"Defeated Text Position", resultDefeatedPosition_},
	    {"Defeated Text Size",     resultDefeatedSize_    },
	    {"Defeated Digit Size",    defeatedSize_          },
	};

	// PRESS SPACE
	LayoutEditData pressSpaceItems[] = {
	    {"Press Space Position", pressSpacePosition_},
	    {"Press Space Size",     pressSpaceSize_    },
	};

	// 編集グループ一覧
	const LayoutGroupData groups[] = {
	    {"Panel",       panelItems,      2, nullptr,           0,                        nullptr,          ImGuiTreeNodeFlags_DefaultOpen},

	    {"Stage",       stageItems,      4, nullptr,           0,                        nullptr,          ImGuiTreeNodeFlags_DefaultOpen},

	    {"Time",        timeItems,       6, timePosition_,     kTimeDigitCount,          "Time Digit",     ImGuiTreeNodeFlags_DefaultOpen},

	    {"Defeated",    defeatedItems,   3, defeatedPosition_, kDefeatedCountDigitCount, "Defeated Digit", ImGuiTreeNodeFlags_DefaultOpen},

	    {"Press Space", pressSpaceItems, 2, nullptr,           0,                        nullptr,          0                             },
	};

	ImGui::Begin("ClearScene Result Editor");

	// CLEARモデル
	ImGui::DragFloat("CLEAR Scale", &clearTitleScale_, 0.05f, 0.1f, 20.0f);

	// グループごとに編集項目を表示
	for (const LayoutGroupData& group : groups) {

		if (!ImGui::CollapsingHeader(group.name, group.flags)) {
			continue;
		}

		// 通常の編集項目
		for (int i = 0; i < group.itemCount; i++) {
			const LayoutEditData& item = group.items[i];

			EditLayoutItem(item.label, item.value);
		}

		// 数字の表示位置
		for (int i = 0; i < group.digitCount; i++) {
			char label[64];

			sprintf_s(label, "%s %d Position", group.digitLabel, i + 1);

			EditDigitPosition(label, group.digitPositions[i]);
		}
	}

	// レイアウト保存・読み込み
	ImGui::Separator();

	if (ImGui::Button("Save Layout")) {
		Save();
	}

	ImGui::SameLine();

	if (ImGui::Button("Load Layout")) {
		Load();
	}

	ImGui::SameLine();

	if (ImGui::Button("Reset Layout")) {
		Reset();
	}

	ImGui::End();

#endif
}

ClearSceneLayout::ClearSceneLayout() { Reset(); }