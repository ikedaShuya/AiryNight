#pragma once

class ClearSceneLayout {

public:

	// 表示桁数
	static constexpr int kTimeDigitCount = 4;
	static constexpr int kDefeatedCountDigitCount = 2;

	// 初期レイアウトに戻す
	void Reset();

	// レイアウトを保存する
	void Save() const;

	// 保存したレイアウトを読み込む
	void Load();

	// ImGuiでレイアウトを編集する
	void EditWithImGui();

	// CLEARモデルのサイズ
	float GetClearTitleScale() const { return clearTitleScale_; }

	// リザルト背景パネル
	const float (&GetPanelPosition() const)[2] { return panelPosition_; }
	const float (&GetPanelSize() const)[2] { return panelSize_; }

	// ステージ表示
	const float (&GetResultStagePosition() const)[2] { return resultStagePosition_; }
	const float (&GetResultStageSize() const)[2] { return resultStageSize_; }
	const float (&GetStageNumberPosition() const)[2] { return stageNumberPosition_; }
	const float (&GetStageNumberSize() const)[2] { return stageNumberSize_; }

	// クリアタイム表示
	const float (&GetResultTimePosition() const)[2] { return resultTimePosition_; }
	const float (&GetResultTimeSize() const)[2] { return resultTimeSize_; }
	const float (&GetTimePosition() const)[kTimeDigitCount][2] { return timePosition_; }
	const float (&GetTimeSize() const)[2] { return timeSize_; }
	const float (&GetColonPosition() const)[2] { return colonPosition_; }
	const float (&GetColonPosition2() const)[2] { return colonPosition2_; }
	const float (&GetColonSize() const)[2] { return colonSize_; }

	// 敵撃破数表示
	const float (&GetResultDefeatedPosition() const)[2] { return resultDefeatedPosition_; }
	const float (&GetResultDefeatedSize() const)[2] { return resultDefeatedSize_; }
	const float (&GetDefeatedPosition() const)[kDefeatedCountDigitCount][2] { return defeatedPosition_; }
	const float (&GetDefeatedSize() const)[2] { return defeatedSize_; }

	// PRESS SPACE
	const float (&GetPressSpacePosition() const)[2] { return pressSpacePosition_; }
	const float (&GetPressSpaceSize() const)[2] { return pressSpaceSize_; }

	ClearSceneLayout();

private:

	// 保存・読み込みの共通処理
	template<typename Operation> void ProcessLayout(Operation&& process);
	template<typename Operation> void ProcessLayout(Operation&& process) const;

	template<typename Layout, typename Operation> friend void ProcessLayoutItems(Layout& layout, Operation&& process);

	// CLEARモデル
	float clearTitleScale_ = 0.0f;

	// リザルト背景パネル
	float panelPosition_[2]{};
	float panelSize_[2]{};

	// ステージ表示
	float resultStagePosition_[2]{};
	float resultStageSize_[2]{};

	float stageNumberPosition_[2]{};
	float stageNumberSize_[2]{};

	// クリアタイム表示
	float resultTimePosition_[2]{};
	float resultTimeSize_[2]{};

	float timePosition_[kTimeDigitCount][2]{};
	float timeSize_[2]{};

	float colonPosition_[2]{};
	float colonPosition2_[2]{};
	float colonSize_[2]{};

	// 敵撃破数表示
	float resultDefeatedPosition_[2]{};
	float resultDefeatedSize_[2]{};

	float defeatedPosition_[kDefeatedCountDigitCount][2]{};
	float defeatedSize_[2]{};

	// PRESS SPACE
	float pressSpacePosition_[2]{};
	float pressSpaceSize_[2]{};
};