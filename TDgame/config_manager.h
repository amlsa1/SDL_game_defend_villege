#ifndef _CONFIG_MANAGER_H_
#define _CONFIG_MANAGER_H_

#include "map.h"
#include "wave.h"
#include "manager.h"

#include <SDL.h>
#include <string>
#include <cJSON.h>
#include <fstream>
#include <sstream>
#include <iostream>

// ConfigManager：游戏配置与关卡数据的集中管理单例
// 口语化详细说明（非常详细）：
// - 这个类负责加载并保存游戏的各种配置数据，包括窗口基础设置、玩家属性、塔的数据模板、
//   敌人的模板参数，以及关卡波次（wave）信息。
class ConfigManager : public Manager<ConfigManager>
{
	friend class Manager<ConfigManager>;

public:
	// 基础界面/窗口设置模板
	struct BasicTemplate
	{
		std::string window_title = u8"村庄保卫战！"; // 默认窗口标题（UTF-8）
		int window_width = 1280; // 默认宽度
		int window_height = 720; // 默认高度
	};

	// 玩家相关属性模板
	struct PlayerTemplate
	{
		double speed = 3; // 玩家移动速度基数（瓦片单位或像素单位视游戏逻辑）
		double normal_attack_interval = 0.5; // 普通攻击间隔（秒）
		double normal_attack_damage = 0; // 普通攻击基准伤害
		double skill_interval = 10; // 技能冷却时间（秒）
		double skill_damage = 1; // 技能伤害基准
	};

	// 塔的参数模板（支持多级别配置，数组长度取决于需求，这里上限为 10）
	struct TowerTemplate
	{
		double interval[10] = { 1 }; // 每级别的射击间隔（秒）
		double damage[10] = { 25 }; // 每级别的伤害
		double view_range[10] = { 5 }; // 每级别的攻击范围（瓦片为单位）
		double cost[10] = { 50 }; // 每级别的建造费用
		double upgrade_cost[9] = { 75 }; // 每级别升级费用（比级别少 1）
	};

	// 敌人模板：包括生命、速度、伤害、奖励比例、恢复等属性
	struct EnemyTemplate
	{
		double hp = 100; // 基础生命值
		double speed = 1; // 移动速度基数
		double damage = 1; // 对家/玩家造成的伤害
		double reward_ratio = 0.5; // 击杀后奖励金币的比例（与基础奖励相乘）
		double recover_interval = 10; // 自动回血间隔
		double recover_range = 0; // 自动回血的范围（如果适用）
		double recover_intensity = 25; // 恢复强度
	};

public:
	// 地图与波次数据
	Map map; // 地图数据（tiles、尺寸等）
	std::vector<Wave> wave_list; // 关卡的波次序列

	// 当前塔等级（用于读取模板数组的索引）
	int level_archer = 0;
	int level_axeman = 0;
	int level_gunner = 0;

	// 游戏状态标志（用于结束画面等）
	bool is_game_win = true;
	bool is_game_over = false;
	SDL_Rect rect_tile_map = { 0 };

	// 各种模板实例，游戏中会读取这些值来调整行为
	BasicTemplate basic_template;

	PlayerTemplate player_template;

	TowerTemplate archer_template;
	TowerTemplate axeman_template;
	TowerTemplate gunner_template;

	EnemyTemplate slim_template;
	EnemyTemplate king_slim_template;
	EnemyTemplate skeleton_template;
	EnemyTemplate goblin_template;
	EnemyTemplate goblin_priest_template;

	// 一些常量：初始生命、初始金币、每个金币道具给的金币数
	const double num_initial_hp = 10;
	const double num_initial_coin = 100;
	const double num_coin_per_prop = 10;

public:
	// 解析并加载关卡文件（level.json）到 wave_list
	// 返回 true 表示加载成功并且至少有一组波次
	bool load_level_config(const std::string& path)
	{
		std::ifstream file(path);

		if (!file.good()) return false; // 无法打开文件或文件不可读

		// 把整个文件读成字符串，交给 cJSON 解析
		std::stringstream str_stream;
		str_stream << file.rdbuf(); file.close();

		cJSON* json_root = cJSON_Parse(str_stream.str().c_str());

		if (!json_root) return false; // 解析失败

		// 期望根节点是一个 JSON 数组（每个元素代表一波敌人）
		if (json_root->type != cJSON_Array)
		{
			cJSON_Delete(json_root);
			return false;
		}

		cJSON* json_wave = nullptr;
		// 遍历数组的每一项（每一项应为对象）
		cJSON_ArrayForEach(json_wave, json_root)
		{
			if (json_wave->type != cJSON_Object)
				continue; // 非对象项跳过

			wave_list.emplace_back(); // 在末尾添加一个默认的 Wave 对象
			Wave& wave = wave_list.back(); // 引用到刚添加的元素，方便填充

			// rewards 字段（可选）：表示击败整波的奖励金币数
			cJSON* json_wave_rewards = cJSON_GetObjectItem(json_wave, "rewards");
			if (json_wave_rewards && json_wave_rewards->type == cJSON_Number)
				wave.rawards = json_wave_rewards->valuedouble;
			// interval 字段（可选）：波与波之间的等待时间
			cJSON* json_wave_interval = cJSON_GetObjectItem(json_wave, "interval");
			if (json_wave_interval && json_wave_interval->type == cJSON_Number)
				wave.interval = json_wave_interval->valuedouble;
			// spawn_list 字段：一个数组，里面是 spawn 事件对象
			cJSON* json_wave_spawn_list = cJSON_GetObjectItem(json_wave, "spawn_list");
			if (json_wave_spawn_list && json_wave_spawn_list->type == cJSON_Array)
			{
				cJSON* json_spawn_event = nullptr;
				// 对 spawn_list 里的每个 spawn_event 对象进行解析
				cJSON_ArrayForEach(json_spawn_event, json_wave_spawn_list)
				{
					if (json_spawn_event->type != cJSON_Object)
						continue;

					wave.spawn_event_list.emplace_back();
					Wave::SpawnEvent& spawn_event = wave.spawn_event_list.back();

					// interval 字段（秒）
					cJSON* json_spawn_event_interval = cJSON_GetObjectItem(json_spawn_event, "interval");
					if (json_spawn_event_interval && json_spawn_event_interval->type == cJSON_Number)
						spawn_event.interval = json_spawn_event_interval->valuedouble;
					// point 字段（出生点索引）
					cJSON* json_spawn_event_spawn_point = cJSON_GetObjectItem(json_spawn_event, "point");
					if (json_spawn_event_spawn_point && json_spawn_event_spawn_point->type == cJSON_Number)
						spawn_event.spawn_point = json_spawn_event_spawn_point->valueint;
					// enemy 字段（字符串），映射到 EnemyType 枚举
					cJSON* json_spawn_event_enemy_type = cJSON_GetObjectItem(json_spawn_event, "enemy");
					if (json_spawn_event_enemy_type && json_spawn_event_enemy_type->type == cJSON_String)
					{
						const std::string str_enemy_type = json_spawn_event_enemy_type->valuestring;
						if (str_enemy_type == "Slim")
							spawn_event.enemy_type = EnemyType::Slim;
						else if (str_enemy_type == "KingSlim")
							spawn_event.enemy_type = EnemyType::KingSlim;
						else if (str_enemy_type == "Skeleton")
							spawn_event.enemy_type = EnemyType::Skeleton;
						else if (str_enemy_type == "Goblin")
							spawn_event.enemy_type = EnemyType::Goblin;
						else if (str_enemy_type == "GoblinPriest")
							spawn_event.enemy_type = EnemyType::GoblinPriest;
					}
				}

				// 如果这个 wave 解析后 spawn_event_list 还是空，表示没有可用的出生事件，那么把这个 wave 弹回去
				if (wave.spawn_event_list.empty())
					wave_list.pop_back();
			}
		}

		cJSON_Delete(json_root); // 解析完成后释放 JSON 根对象

		// 如果最终没有任何有效的 wave，则认为加载失败
		if (wave_list.empty())
			return false;

		return true; // 成功解析并加载至少一波
	}

	// 解析并加载游戏配置（config.json），包括模板和基础设置
	bool load_game_config(const std::string& path)
	{
		std::ifstream file(path);
		if (!file.good()) return false; // 无法打开文件

		std::stringstream str_stream;
		str_stream << file.rdbuf(); file.close();

		cJSON* json_root = cJSON_Parse(str_stream.str().c_str());
		if (!json_root || json_root->type != cJSON_Object) return false; // 根节点不是对象则失败

		// 期望根对象中包含 basic/player/tower/enemy 四个子对象
		cJSON* json_basic = cJSON_GetObjectItem(json_root, "basic");
		cJSON* json_player = cJSON_GetObjectItem(json_root, "player");
		cJSON* json_tower = cJSON_GetObjectItem(json_root, "tower");
		cJSON* json_enemy = cJSON_GetObjectItem(json_root, "enemy");

		if (!json_basic || !json_player || !json_tower || !json_enemy
			|| json_basic->type != cJSON_Object
			|| json_player->type != cJSON_Object
			|| json_tower->type != cJSON_Object
			|| json_enemy->type != cJSON_Object)
		{
			cJSON_Delete(json_root);
			return false; // 必需字段缺失或类型不对
		}

		// 下面调用多个辅助解析函数，把 JSON 对象的字段填入模板结构中
		parse_basic_template(basic_template, json_basic);

		parse_player_template(player_template, json_player);

		parse_tower_template(archer_template, cJSON_GetObjectItem(json_tower, "archer"));
		parse_tower_template(axeman_template, cJSON_GetObjectItem(json_tower, "axeman"));
		parse_tower_template(gunner_template, cJSON_GetObjectItem(json_tower, "gunner"));

		parse_enemy_template(slim_template, cJSON_GetObjectItem(json_enemy, "slim"));
		parse_enemy_template(king_slim_template, cJSON_GetObjectItem(json_enemy, "king_slim"));
		parse_enemy_template(skeleton_template, cJSON_GetObjectItem(json_enemy, "skeleton"));
		parse_enemy_template(goblin_template, cJSON_GetObjectItem(json_enemy, "goblin"));
		parse_enemy_template(goblin_priest_template, cJSON_GetObjectItem(json_enemy, "goblin_priest"));

		cJSON_Delete(json_root);
		return true; // 成功解析
	}

protected:
	ConfigManager() = default;
	~ConfigManager() = default;

private:
	// 下面是一些帮助函数：把 JSON 对象解析到对应的模板结构体里
	void parse_basic_template(BasicTemplate& tpl, cJSON* json_root)
	{
		if (!json_root || json_root->type != cJSON_Object) return;

		cJSON* json_window_title = cJSON_GetObjectItem(json_root, "window_title");
		cJSON* json_window_width = cJSON_GetObjectItem(json_root, "window_width");
		cJSON* json_window_height = cJSON_GetObjectItem(json_root, "window_height");

		if (json_window_title && json_window_title->type == cJSON_String)
			tpl.window_title = json_window_title->valuestring;
		if (json_window_width && json_window_width->type == cJSON_Number)
			tpl.window_width = json_window_width->valueint;
		if (json_window_height && json_window_height->type == cJSON_Number)
			tpl.window_height = json_window_height->valueint;
	}

	void parse_player_template(PlayerTemplate& tpl, cJSON* json_root)
	{
		if (!json_root || json_root->type != cJSON_Object) return;

		cJSON* json_speed = cJSON_GetObjectItem(json_root, "speed");
		cJSON* json_normal_attack_interval = cJSON_GetObjectItem(json_root, "normal_attack_interval");
		cJSON* json_normal_attack_damage = cJSON_GetObjectItem(json_root, "normal_attack_damage");
		cJSON* json_skill_interval = cJSON_GetObjectItem(json_root, "skill_interval");
		cJSON* json_skill_damage = cJSON_GetObjectItem(json_root, "skill_damage");

		if (json_speed && json_speed->type == cJSON_Number)
			tpl.speed = json_speed->valuedouble;
		if (json_normal_attack_interval && json_normal_attack_interval->type == cJSON_Number)
			tpl.normal_attack_interval = json_normal_attack_interval->valuedouble;
		if (json_normal_attack_damage && json_normal_attack_damage->type == cJSON_Number)
			tpl.normal_attack_damage = json_normal_attack_damage->valuedouble;
		if (json_skill_interval && json_skill_interval->type == cJSON_Number)
			tpl.skill_interval = json_skill_interval->valuedouble;
		if (json_skill_damage && json_skill_damage->type == cJSON_Number)
			tpl.skill_damage = json_skill_damage->valuedouble;
	}

	void parse_number_array(double* ary, int max_len, cJSON* json_root)
	{
		if (!json_root || json_root->type != cJSON_Array)
			return;

		int idx = -1;
		cJSON* json_element = nullptr;
		cJSON_ArrayForEach(json_element, json_root)
		{
			idx++;
			if (json_element->type != cJSON_Number || idx >= max_len)
				continue;

			ary[idx] = json_element->valuedouble;
		}
	}

	void parse_tower_template(TowerTemplate& tpl, cJSON* json_root)
	{
		if (!json_root || json_root->type != cJSON_Object) return;

		cJSON* json_interval = cJSON_GetObjectItem(json_root, "interval");
		cJSON* json_damage = cJSON_GetObjectItem(json_root, "damage");
		cJSON* json_view_range = cJSON_GetObjectItem(json_root, "view_range");
		cJSON* json_cost = cJSON_GetObjectItem(json_root, "cost");
		cJSON* json_upgrade_cost = cJSON_GetObjectItem(json_root, "upgrade_cost");

		parse_number_array(tpl.interval, 10, json_interval);
		parse_number_array(tpl.damage, 10, json_damage);
		parse_number_array(tpl.view_range, 10, json_view_range);
		parse_number_array(tpl.cost, 10, json_cost);
		parse_number_array(tpl.upgrade_cost, 9, json_upgrade_cost);
	}

	void parse_enemy_template(EnemyTemplate& tpl, cJSON* json_root)
	{
		if (!json_root || json_root->type != cJSON_Object) return;

		cJSON* json_hp = cJSON_GetObjectItem(json_root, "hp");
		cJSON* json_speed = cJSON_GetObjectItem(json_root, "speed");
		cJSON* json_damage = cJSON_GetObjectItem(json_root, "damage");
		cJSON* json_reward_ratio = cJSON_GetObjectItem(json_root, "reward_ratio");
		cJSON* json_recover_interval = cJSON_GetObjectItem(json_root, "recover_interval");
		cJSON* json_recover_range = cJSON_GetObjectItem(json_root, "recover_range");
		cJSON* json_recover_intensity = cJSON_GetObjectItem(json_root, "recover_intensity");

		if (json_hp && json_hp->type == cJSON_Number)
			tpl.hp = json_hp->valuedouble;
		if (json_speed && json_speed->type == cJSON_Number)
			tpl.speed = json_speed->valuedouble;
		if (json_damage && json_damage->type == cJSON_Number)
			tpl.damage = json_damage->valuedouble;
		if (json_reward_ratio && json_reward_ratio->type == cJSON_Number)
			tpl.reward_ratio = json_reward_ratio->valuedouble;
		if (json_recover_interval && json_recover_interval->type == cJSON_Number)
			tpl.recover_interval = json_recover_interval->valuedouble;
		if (json_recover_range && json_recover_range->type == cJSON_Number)
			tpl.recover_range = json_recover_range->valuedouble;
		if (json_recover_intensity && json_recover_intensity->type == cJSON_Number)
			tpl.recover_intensity = json_recover_intensity->valuedouble;
	}

};


#endif // !_CONFIG_MANAGER_H_
