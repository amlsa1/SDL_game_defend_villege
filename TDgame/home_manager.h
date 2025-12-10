#ifndef _HOME_MANAGER_H_
#define _HOME_MANAGER_H_

#include "manager.h"
#include "config_manager.h"
#include "resources_manager.h"

// HomeManager：管理基地（Home）的生命值（HP）单例
// 口语化说明：
// - 这个类负责保存并管理基地的当前生命值（num_hp）。
// - 当基地被敌人攻击导致生命值降低时，通过 decrease_hp() 更新数值并播放受伤音效。
// - 如果生命降为 0，会修改 ConfigManager 的状态，标记游戏为失败并结束游戏流程。
// - HomeManager 继承自 Manager<HomeManager>，因此是一个单例（使用 Manager::instance() 获取）。
class HomeManager : public Manager<HomeManager>
{
	friend class Manager<HomeManager>; // 允许基类在单例创建时访问受保护构造函数

public:
	// 返回当前基地生命值（可以是小数，但游戏中通常当作整数显示）
	double get_current_hp_num()
	{
		return num_hp; // 直接返回内部记录的生命值
	}

	// 减少基地生命值并处理相关后果
	// 参数：val - 要扣除的生命值数量
	void decrease_hp(double val)
	{
		num_hp -= val; // 扣血：直接从当前生命值中减去传入的值

		// 保护下限：生命不能降为负数，最低为 0
		if (num_hp < 0)
			num_hp = 0;

		// 播放基地被攻击的音效（从 ResourcesManager 的音效池中取）
		static const ResourcesManager::SoundPool& sound_pool
			= ResourcesManager::instance()->get_sound_pool();

		// 这里用 Mix_PlayChannel 播放一次受伤音效，-1 表示自动选择空闲通道
		Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_HomeHurt)->second, 0);

		// 如果生命降为 0，说明防守失败：把游戏的状态写入到配置单例中
		// 具体行为：标记 is_game_win = false（玩家失败），并把 is_game_over 设为 true
		// 上层 GameManager / 主循环会检测到 is_game_over 并触发结束流程（播放失败音效、显示横幅等）
		if (num_hp <= 0)
		{
			ConfigManager* cfg = ConfigManager::instance();
			cfg->is_game_win = false; // 标记为失败
			cfg->is_game_over = true; // 标记游戏结束
		}
	}

protected:
	// 构造函数为受保护，确保只能通过 Manager<HomeManager>::instance() 创建单例
	HomeManager()
	{
		// 初始生命值从配置中读取（ConfigManager 是单例，包含全局游戏参数）
		num_hp = ConfigManager::instance()->num_initial_hp;
	}

	~HomeManager() = default; // 析构函数默认，单例通常在程序结束时由 OS 回收

private:
	// 内部记录的当前生命值
	double num_hp = 0;
};


#endif // !_HOME_MANAGER_H_
