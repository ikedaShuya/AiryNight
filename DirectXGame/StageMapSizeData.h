#pragma once

struct StageMapSizeData {
	const char* name;
	int width;
	int height;
};

inline constexpr StageMapSizeData kStageMapSizeDatas[] = {
    {"60 x 25",  60,  25},
    {"100 x 35", 100, 35},
    {"150 x 50", 150, 50},
};

inline constexpr int kStageMapSizeDataCount = sizeof(kStageMapSizeDatas) / sizeof(kStageMapSizeDatas[0]);