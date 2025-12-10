#ifndef _WAVE_MANAGER_H_
#define _WAVE_MANAGER_H_

#include "timer.h"               // 用于计时，控制波次间隔和敌人生成间隔
#include "manager.h"             // 单例模式基类，确保WaveManager全局唯一
#include "config_manager.h"      // 配置管理器，用于获取波次数据和游戏状态
#include "enemy_manager.h"       // 敌人管理器，用于生成敌人
#include "coin_manager.h"        // 金币管理器，用于发放波次奖励
#include <algorithm>             // 提供std::max函数，用于设置最小等待时间
#include <iostream>              // 用于输出调试信息

// 波次管理器：负责控制游戏中敌人波次的生成逻辑
// 功能包括：
// 1. 按照配置的波次数据（从ConfigManager获取）依次启动每一波敌人
// 2. 控制波次之间的等待时间和同一波内敌人的生成间隔
// 3. 当一波敌人全部被消灭后，自动准备下一波，直到所有波次结束
// 4. 提供查询接口，供UI等其他系统获取波次相关信息（当前波次、剩余时间等）
class WaveManager : public Manager<WaveManager>
{
	// 允许Manager基类访问私有构造函数，确保单例模式正确实现
	friend class Manager<WaveManager>;

public:
	// 每帧更新函数：处理波次状态、计时器更新和波次切换逻辑
	// delta：当前帧与上一帧的时间间隔（秒），用于计时器更新
	void on_update(double delta)
	{
		// 获取配置管理器的单例实例，用于访问波次数据和游戏状态
		static ConfigManager* instance = ConfigManager::instance();

		// 如果游戏已经结束（失败或胜利），直接返回，不处理波次逻辑
		if (instance->is_game_over)
			return;

		// 根据波次是否开始，更新对应的计时器
		// 未开始时，更新"波次启动计时器"（等待下一波开始）
		// 已开始时，更新"敌人生成计时器"（控制当前波内敌人的生成间隔）
		if (!is_wave_started)
			timer_start_wave.on_update(delta);
		else
			timer_spawn_enemy.on_update(delta);

		// 检查是否可以进入下一波：
		// 条件1：当前波次的所有敌人已经生成（is_spawned_last_enemy为true）
		// 条件2：当前波次的所有敌人已经被消灭（EnemyManager::check_cleared()返回true）
		if (is_spawned_last_enemy && EnemyManager::instance()->check_cleared())
		{
			// 发放当前波次的金币奖励（从配置中获取当前波的奖励值）
			CoinManager::instance()->increase_coin(instance->wave_list[idx_wave].rawards);

			// 切换到下一波
			idx_wave++;

			// 检查是否所有波次都已结束
			if (idx_wave >= instance->wave_list.size())
			{
				// 所有波次结束，设置游戏胜利和结束状态
				instance->is_game_win = true;
				instance->is_game_over = true;
			}
			else
			{
				// 还有剩余波次，重置当前波次的生成状态，准备下一波
				idx_spawn_event = 0;           // 重置当前波次的生成事件索引（从第0个事件开始）
				is_wave_started = false;       // 标记波次未开始（进入等待状态）
				is_spawned_last_enemy = false; // 标记当前波次尚未生成所有敌人

				// 获取下一波的配置数据
				const Wave& wave = instance->wave_list[idx_wave];
				// 设置下一波的启动等待时间（最小0.01秒，避免间隔为0导致立即启动）
				double wait = std::max(0.01, wave.interval);
				timer_start_wave.set_wait_time(wait);
				timer_start_wave.restart();    // 重启"波次启动计时器"
			}
		}
	}

	// 以下是查询接口，供UI或其他系统获取波次相关信息

	// 获取当前波次的索引（从0开始）
	int get_current_wave_index() const { return idx_wave; }

	// 获取总波次数量
	int get_total_waves() const { return (int)ConfigManager::instance()->wave_list.size(); }

	// 判断当前波次是否正在进行（已开始生成敌人）
	bool is_wave_active() const { return is_wave_started; }

	// 判断当前波次的所有敌人是否已生成完毕
	bool is_wave_spawning_finished() const { return is_spawned_last_enemy; }

	// 获取当前波次已生成的敌人事件数量（即已生成多少个敌人）
	int get_current_wave_spawned_count() const { return idx_spawn_event; }

	// 获取当前波次的总敌人事件数量（即该波共有多少个敌人要生成）
	int get_current_wave_total_count() const
	{
		const auto& waves = ConfigManager::instance()->wave_list;
		// 检查当前波次索引是否有效
		if (idx_wave >= 0 && idx_wave < (int)waves.size())
			return (int)waves[idx_wave].spawn_event_list.size();
		return 0;
	}

	// 获取距离下一波开始的剩余时间（秒）
	// 如果当前波次正在进行，则返回0
	double get_time_to_next_wave() const
	{
		if (!is_wave_started)
			return timer_start_wave.get_remaining();
		return 0.0;
	}

protected:
	// 构造函数：初始化波次管理器，设置第一波的启动计时器
	WaveManager()
	{
		// 获取配置中的所有波次数据
		static const std::vector<Wave>& wave_list = ConfigManager::instance()->wave_list;

		// 如果没有波次数据，直接返回（不初始化）
		if (wave_list.empty()) return;

		// 初始化"波次启动计时器"：
		// 设置为一次性触发（触发后不重复，需要手动重启）
		timer_start_wave.set_one_shot(true);
		// 设置第一波的启动等待时间（最小0.01秒，避免配置为0时立即启动）
		double initial_wait = std::max(0.01, wave_list[0].interval);
		timer_start_wave.set_wait_time(initial_wait);
		// 设置"波次启动计时器"超时回调：当等待时间结束，开始当前波次
		timer_start_wave.set_on_timeout(
			[&]()
			{
				is_wave_started = true;  // 标记当前波次已开始

				// 如果当前波次有生成事件（即有敌人要生成），启动"敌人生成计时器"
				if (!wave_list[idx_wave].spawn_event_list.empty())
				{
					// 设置第一个生成事件的间隔时间（最小0.01秒）
					double iv = std::max(0.01, wave_list[idx_wave].spawn_event_list[0].interval);
					timer_spawn_enemy.set_wait_time(iv);
					timer_spawn_enemy.restart();  // 重启"敌人生成计时器"
				}
			}
		);

		// 初始化"敌人生成计时器"：
		// 设置为一次性触发（每个敌人生成后，需要手动设置下一个间隔）
		timer_spawn_enemy.set_one_shot(true);
		// 设置超时回调：生成下一个敌人
		timer_spawn_enemy.set_on_timeout([&]() { spawn_next_event(); });

		// 注意：通过设置最小等待时间（0.01秒），避免了间隔为0时的无限递归生成问题
		// 即使配置中间隔为0，计时器也会在极短时间后触发，而非立即递归
	}

	// 析构函数：默认实现（无需额外操作）
	~WaveManager() = default;

private:
	// 私有成员变量

	int idx_wave = 0;                  // 当前波次的索引（从0开始）
	int idx_spawn_event = 0;           // 当前波次中已处理的生成事件索引（即已生成多少个敌人）
	Timer timer_start_wave;            // 波次启动计时器：用于控制波次开始前的等待时间
	Timer timer_spawn_enemy;           // 敌人生成计时器：用于控制同一波内敌人的生成间隔
	bool is_wave_started = false;      // 标记当前波次是否已开始（是否正在生成敌人）
	bool is_spawned_last_enemy = false;// 标记当前波次是否已生成所有敌人

	// 生成下一个敌人（处理当前波次的下一个生成事件）
	void spawn_next_event()
	{
		// 获取所有波次数据
		const std::vector<Wave>& wave_list = ConfigManager::instance()->wave_list;
		// 检查当前波次索引是否有效（防止越界）
		if (idx_wave < 0 || idx_wave >= (int)wave_list.size()) return;

		// 获取当前波次的所有生成事件（每个事件对应生成一个敌人）
		const std::vector<Wave::SpawnEvent>& spawn_event_list = wave_list[idx_wave].spawn_event_list;
		// 检查是否已处理完当前波次的所有生成事件
		if (idx_spawn_event >= (int)spawn_event_list.size())
		{
			is_spawned_last_enemy = true;  // 标记当前波次已生成所有敌人
			return;
		}

		// 获取当前要处理的生成事件
		const Wave::SpawnEvent& spawn_event = spawn_event_list[idx_spawn_event];
		// 输出调试信息：生成的敌人类型、生成点、当前波次和事件索引
		std::cerr << "WaveManager: spawning enemy type=" << (int)spawn_event.enemy_type << " point=" << spawn_event.spawn_point << " (wave=" << idx_wave << ", event=" << idx_spawn_event << ")\n";
		// 通过敌人管理器生成对应的敌人（类型和生成点从事件中获取）
		EnemyManager::instance()->spawn_enemy(spawn_event.enemy_type, spawn_event.spawn_point);

		// 移动到下一个生成事件
		idx_spawn_event++;

		// 检查是否已处理完当前波次的所有生成事件
		if (idx_spawn_event >= (int)spawn_event_list.size())
		{
			is_spawned_last_enemy = true;  // 标记当前波次已生成所有敌人
			return;
		}

		// 还有未处理的生成事件，设置下一个敌人的生成间隔（最小0.01秒）
		double next_iv = std::max(0.01, spawn_event_list[idx_spawn_event].interval);
		timer_spawn_enemy.set_wait_time(next_iv);
		timer_spawn_enemy.restart();  // 重启"敌人生成计时器"，等待下一个敌人生成
	}

};

#endif // !_WAVE_MANAGER_H_