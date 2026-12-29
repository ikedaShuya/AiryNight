#include "MapChipField.h"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <map>
#include <sstream>
#include <utility>

using namespace KamataEngine;

namespace {

const std::map<std::string, MapChipType> mapChipTable = {
    {"0", MapChipType::kBlank},
    {"1", MapChipType::kBlock},
};

}

// マップの範囲内か確認する
bool MapChipField::IsValidIndex(uint32_t xIndex, uint32_t yIndex) const { return xIndex < numBlockHorizontal_ && yIndex < numBlockVertical_; }

void MapChipField::ResetMapChipData() {
	mapChipData_.data.clear();
	mapChipData_.data.resize(numBlockVertical_);
	for (std::vector<MapChipType>& mapChipDataLine : mapChipData_.data) {
		mapChipDataLine.resize(numBlockHorizontal_, MapChipType::kBlank);
	}
}

void MapChipField::ResizeMap(uint32_t width, uint32_t height) {

	width = (std::max)(1u, (std::min)(width, 500u));
	height = (std::max)(1u, (std::min)(height, 200u));

	// 変更前のマップサイズ
	uint32_t oldWidth = numBlockHorizontal_;
	uint32_t oldHeight = numBlockVertical_;

	// 新しいマップデータ
	std::vector<std::vector<MapChipType>> resizedData(height, std::vector<MapChipType>(width, MapChipType::kBlank));

	// 変更前のすべてのブロックを新しいマス目へ移動
	for (uint32_t oldY = 0; oldY < oldHeight; oldY++) {
		for (uint32_t oldX = 0; oldX < oldWidth; oldX++) {

			if (mapChipData_.data[oldY][oldX] != MapChipType::kBlock) {
				continue;
			}

			// X座標を新しいマップの大きさに合わせる
			uint32_t newX = 0;

			if (oldWidth > 1) {
				newX = (oldX * (width - 1) + (oldWidth - 1) / 2) / (oldWidth - 1);
			}

			// Y座標を新しいマップの大きさに合わせる
			uint32_t newY = 0;

			if (oldHeight > 1) {
				newY = (oldY * (height - 1) + (oldHeight - 1) / 2) / (oldHeight - 1);
			}

			// 新しい位置にブロックを配置
			resizedData[newY][newX] = MapChipType::kBlock;
		}
	}

	// マップサイズを更新
	numBlockHorizontal_ = width;
	numBlockVertical_ = height;
	mapChipData_.data = std::move(resizedData);
}

void MapChipField::LoadMapChipCsv(const std::string& filePath) {
	std::ifstream file(filePath);
	assert(file.is_open());

	std::vector<std::vector<MapChipType>> loadedData;
	std::string line;
	uint32_t maxWidth = 0;

	while (std::getline(file, line)) {
		if (line.empty()) {
			continue;
		}

		std::vector<MapChipType> row;
		std::istringstream lineStream(line);
		std::string word;

		while (std::getline(lineStream, word, ',')) {
			auto it = mapChipTable.find(word);
			if (it != mapChipTable.end()) {
				row.push_back(it->second);
			} else {
				row.push_back(MapChipType::kBlank);
			}
		}

		maxWidth = (std::max)(maxWidth, static_cast<uint32_t>(row.size()));
		loadedData.push_back(std::move(row));
	}

	if (loadedData.empty() || maxWidth == 0) {
		numBlockHorizontal_ = kDefaultNumBlockHorizontal;
		numBlockVertical_ = kDefaultNumBlockVertical;
		ResetMapChipData();
		return;
	}

	numBlockHorizontal_ = maxWidth;
	numBlockVertical_ = static_cast<uint32_t>(loadedData.size());
	mapChipData_.data.assign(numBlockVertical_, std::vector<MapChipType>(numBlockHorizontal_, MapChipType::kBlank));

	for (uint32_t y = 0; y < numBlockVertical_; ++y) {
		uint32_t rowWidth = static_cast<uint32_t>(loadedData[y].size());
		for (uint32_t x = 0; x < rowWidth; ++x) {
			mapChipData_.data[y][x] = loadedData[y][x];
		}
	}
}

MapChipType MapChipField::GetMapChipTypeByIndex(uint32_t xIndex, uint32_t yIndex) {
	if (!IsValidIndex(xIndex, yIndex)) {
		return MapChipType::kBlank;
	}
	return mapChipData_.data[yIndex][xIndex];
}

Vector3 MapChipField::GetMapChipPositionByIndex(uint32_t xIndex, uint32_t yIndex) {
	if (!IsValidIndex(xIndex, yIndex)) {
		return Vector3(0.0f, 0.0f, 0.0f);
	}
	return Vector3(kBlockWidth * xIndex, kBlockHeight * (numBlockVertical_ - 1 - yIndex), 0);
}

MapChipField::IndexSet MapChipField::GetMapChipIndexSetByPosition(const Vector3& position) {
	IndexSet indexSet = {};
	indexSet.xIndex = static_cast<uint32_t>((std::max)(0.0f, (position.x + kBlockWidth / 2.0f) / kBlockWidth));
	indexSet.yIndex = numBlockVertical_ - 1 - static_cast<uint32_t>((std::max)(0.0f, (position.y + kBlockHeight / 2.0f) / kBlockHeight));
	return indexSet;
}

MapChipField::Rect MapChipField::GetRectByIndex(uint32_t xIndex, uint32_t yIndex) {
	Vector3 center = GetMapChipPositionByIndex(xIndex, yIndex);
	Rect rect{};
	rect.left = center.x - kBlockWidth / 2.0f;
	rect.right = center.x + kBlockWidth / 2.0f;
	rect.bottom = center.y - kBlockHeight / 2.0f;
	rect.top = center.y + kBlockHeight / 2.0f;
	return rect;
}

void MapChipField::SetMapChipTypeByIndex(uint32_t xIndex, uint32_t yIndex, MapChipType type) {
	if (!IsValidIndex(xIndex, yIndex)) {
		return;
	}
	mapChipData_.data[yIndex][xIndex] = type;
}

bool MapChipField::SaveMapChipCsv(const std::string& filePath) {
	std::ofstream file(filePath);

	if (!file.is_open()) {
		return false;
	}

	for (uint32_t y = 0; y < numBlockVertical_; ++y) {
		for (uint32_t x = 0; x < numBlockHorizontal_; ++x) {
			file << (mapChipData_.data[y][x] == MapChipType::kBlock ? "1" : "0");

			if (x + 1 < numBlockHorizontal_) {
				file << ",";
			}
		}
		file << "\n";
	}

	// 書き込みエラーを確認
	if (!file.good()) {
		return false;
	}

	file.close();

	return !file.fail();
}