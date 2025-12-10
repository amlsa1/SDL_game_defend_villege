#ifndef _WAVE_H_
#define _WAVE_H_


#include"enemy_type.h"

#include<vector>

// Wave: 描述游戏中一波敌人生成的配置结构
// 说明：通常从 level.json 等配置文件解析得到若干 Wave 对象，游戏运行时根据 Wave 的配置
//      来控制敌人的生成节奏、生成点和奖励。
struct Wave
{
	// SpawnEvent: 表示一次生成事件（可能是一只敌人或一组敌人在指定时间点生成）
	// 字段：
	//  - interval: 与上一事件的时间间隔（秒），为 0 意味立即生成（或者由 WaveManager 决定如何处理）
	//  - spawn_point: 生成点 id（对应 Map 中 special_flag 指定的生成点 id），表示从哪个位置出生
	//  - enemy_type: 要生成的敌人类型（EnemyType 枚举）
	struct SpawnEvent 
	{
		double interval = 0; // 本次生成相对于上一次生成的延迟（秒）
		int spawn_point = 1; // 生成点 id（地图中配置的 special_flag 值）
		EnemyType enemy_type = EnemyType::Slim; // 敌人类型，默认 Slim

	};

	// Wave 层面的字段：
	// - rawards: 击败这一波后获得的金币奖励（示例字段名，来自你的 json）
	// - interval: 这一波的延迟（即从上一波结束到本波开始的等待时间，秒）
	// - spawn_event_list: 按顺序执行的生成事件列表
	double rawards = 0; // 击败该波获得的奖励金币
	double interval = 0; // 本波开始前的等待时间（秒）
	std::vector<SpawnEvent> spawn_event_list; // 本波内的生成事件序列
};


#endif // !_WAVE_H_
