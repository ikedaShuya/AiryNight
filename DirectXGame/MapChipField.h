#pragma once
#include "KamataEngine.h"

enum class MapChipType {
	kBlank, // 空白
	kBlock, // ブロック
};

/// <summary>
/// マップチップフィールド
/// </summary>
class MapChipField {
public:
	void ResetMapChipData();

	// 横幅・高さを変更し、マップ全体を新しいサイズに合わせて縮小・拡大する
	void ResizeMap(uint32_t width, uint32_t height);

	void LoadMapChipCsv(const std::string& filePath);

	MapChipType GetMapChipTypeByIndex(uint32_t xIndex, uint32_t yIndex);

	KamataEngine::Vector3 GetMapChipPositionByIndex(uint32_t xIndex, uint32_t yIndex);

	// 要素数
	uint32_t GetNumBlockVertical() const { return numBlockVertical_; }
	uint32_t GetNumBlockHorizontal() const { return numBlockHorizontal_; }

	struct IndexSet {
		uint32_t xIndex;
		uint32_t yIndex;
	};

	IndexSet GetMapChipIndexSetByPosition(const KamataEngine::Vector3& position);

	// 範囲矩形
	struct Rect {
		float left;
		float right;
		float bottom;
		float top;
	};

	Rect GetRectByIndex(uint32_t xIndex, uint32_t yIndex);

	// 指定したマスのマップチップを変更する
	void SetMapChipTypeByIndex(uint32_t xIndex, uint32_t yIndex, MapChipType type);

	// マップチップデータをCSVに保存する
	bool SaveMapChipCsv(const std::string& filePath);

private:

	// マップの範囲内か確認する
	bool IsValidIndex(uint32_t xIndex, uint32_t yIndex) const;

	struct MapChipData {
		std::vector<std::vector<MapChipType>> data;
	};

	// 1ブロックのサイズ
	static inline const float kBlockWidth = 1.0f;
	static inline const float kBlockHeight = 1.0f;

	// 初期サイズ。CSV読み込み時やエディタから変更できる。
	static inline const uint32_t kDefaultNumBlockVertical = 20;
	static inline const uint32_t kDefaultNumBlockHorizontal = 100;

	uint32_t numBlockVertical_ = kDefaultNumBlockVertical;
	uint32_t numBlockHorizontal_ = kDefaultNumBlockHorizontal;
	MapChipData mapChipData_;
};