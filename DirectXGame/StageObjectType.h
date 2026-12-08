#pragma once

// 配置できるオブジェクトの種類
enum class StageObjectType {
	Player,   // 自機
	Enemy,    // 敵
	Goal,     // 旗
	Treasure, // 宝箱
	Trap,     // トラップ
	Item,     // アイテム
	Gate,
};