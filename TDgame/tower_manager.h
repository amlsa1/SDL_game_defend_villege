#pragma once
#ifndef _TOWER_MANAGER_H_
#define _TOWER_MANAGER_H_

#include "tower.h"
#include "tower_type.h"
#include "manager.h"
#include "archer_tower.h"
#include "axeman_tower.h"
#include "gunner_tower.h"
#include "config_manager.h"
#include "resources_manager.h"

#include <vector>

// TowerManager：负责管理所有塔的单例类
// 口语化详细说明：
// - 这个类是放塔/升级/渲染/更新塔的集中点，游戏中所有塔都由它来统一更新和绘制。
// - 它提供了查询建造费用、升级费用和攻击范围的接口，也负责在地图上放置新塔（并播放放塔音效）。
// - 注意：TowerManager 会 new 出 Tower 的子类并把指针存入内部向量 tower_list，当前实现中析构函数是默认的，
//   并没有在销毁时 delete 所有塔（这会导致在程序退出前如果没有手动清理会有内存残留）。
//   如果你希望在退出时释放这些对象，可以在 ~TowerManager() 中遍历并 delete 它们（但当前我们不修改逻辑）。
class TowerManager : public Manager<TowerManager>
{
	friend class Manager<TowerManager>;

public:
	// 每帧调用，更新所有塔的逻辑（例如动画、自动开火等）
	void on_update(double delta)
	{
		for (Tower* tower : tower_list)
			tower->on_update(delta);
	}

	// 每帧渲染所有塔
	void on_render(SDL_Renderer* renderer)
	{
		for (Tower* tower : tower_list)
			tower->on_render(renderer);
	}

	// 查询放置某类塔所需的费用（从 ConfigManager 的模板中读取当前等级对应的 cost）
	// 口语说明：不要直接 hardcode 值，塔的费用由配置文件管理，当前等级索引在 ConfigManager 中维护
	double get_place_cost(TowerType type)
	{
		static ConfigManager* instance = ConfigManager::instance();

		switch (type)
		{
		case Archer:
			return instance->archer_template.cost[instance->level_archer];
			break;
		case Axeman:
			return instance->axeman_template.cost[instance->level_axeman];
			break;
		case Gunner:
			return instance->gunner_template.cost[instance->level_gunner];
			break;
		}

		return 0; // 未知类型容错返回 0
	}

	// 查询升级费用：如果已到最高级（示例中认为 9 是最高级），返回 -1 表示无法再升级
	// 口语说明：外部可以把 -1 当作“已满级 / 不可升级”的标记
	double get_upgrade_cost(TowerType type)
	{
		static ConfigManager* instance = ConfigManager::instance();

		switch (type)
		{
		case Archer:
			return instance->level_archer == 9 ? -1 :
				instance->archer_template.upgrade_cost[instance->level_archer];
			break;
		case Axeman:
			return instance->level_axeman == 9 ? -1 :
				instance->axeman_template.upgrade_cost[instance->level_axeman];
			break;
		case Gunner:
			return instance->level_gunner == 9 ? -1 :
				instance->gunner_template.upgrade_cost[instance->level_gunner];
			break;
		}

		return 0;
	}

	// 查询不同塔的攻击/视野范围（从模板读取）
	double get_damage_range(TowerType type)
	{
		static ConfigManager* instance = ConfigManager::instance();

		switch (type)
		{
		case Archer:
			return instance->archer_template.view_range[instance->level_archer];
			break;
		case Axeman:
			return instance->axeman_template.view_range[instance->level_axeman];
			break;
		case Gunner:
			return instance->gunner_template.view_range[instance->level_gunner];
			break;
		}

		return 0;
	}

	// 在地图上放置一座塔：创建对应类型的对象，设置其世界位置，并标记地图上该瓦片已被占用
	// 参数：type - 塔类型；idx - 地图瓦片索引（SDL_Point）
	// 口语说明：
	// - 这个函数会 new 出具体的塔子类（例如 ArcherTower）并 push_back 到 tower_list，由管理器负责管理后续更新/渲染。
	// - 然后调用 ConfigManager::map.place_tower(idx) 来在地图数据中标记该瓦片已放塔。
	// - 同时播放放塔音效（从 ResourcesManager 的 sound_pool 中取得）。
	void place_tower(TowerType type, const SDL_Point& idx)
	{
		Tower* tower = nullptr;

		switch (type)
		{
		case Archer:
			tower = new ArcherTower();
			break;
		case Axeman:
			tower = new AxemanTower();
			break;
		case Gunner:
			tower = new GunnerTower();
			break;
		default:
			tower = new ArcherTower(); // 容错：未知类型退化为弓手塔
			break;
		}

		static Vector2 position;
		static const SDL_Rect& rect = ConfigManager::instance()->rect_tile_map;

		// 计算塔的中心像素坐标（把瓦片索引转换为像素并加上半个瓦片作为中心）
		position.x = rect.x + idx.x * SIZE_TILE + SIZE_TILE / 2;
		position.y = rect.y + idx.y * SIZE_TILE + SIZE_TILE / 2;
		tower->set_position(position);
		tower_list.push_back(tower); // 把塔加入管理器，后续由 on_update/on_render 管理

		// 在地图数据结构上标记该瓦片已经有塔，防止重复放置
		ConfigManager::instance()->map.place_tower(idx);

		// 播放放塔音效
		static const ResourcesManager::SoundPool& sound_pool
			= ResourcesManager::instance()->get_sound_pool();

		Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_PlaceTower)->second, 0);
	}

	// 升级指定类型的塔：这里并不是给具体某一座塔升级，而是提升该类塔的全局等级（影响所有同类塔的属性）
	// 口语说明：项目目前采用全局等级的方式（ConfigManager::level_*），调用后会提升对应类型的等级直到上限 9
	void upgrade_tower(TowerType type)
	{
		static ConfigManager* instance = ConfigManager::instance();

		switch (type)
		{
		case Archer:
			instance->level_archer = instance->level_archer >= 9 ? 9 : instance->level_archer + 1;
			break;
		case Axeman:
			instance->level_axeman = instance->level_axeman >= 9 ? 9 : instance->level_axeman + 1;
			break;
		case Gunner:
			instance->level_gunner = instance->level_gunner >= 9 ? 9 : instance->level_gunner + 1;
			break;
		}

		// 播放升级音效
		static const ResourcesManager::SoundPool& sound_pool
			= ResourcesManager::instance()->get_sound_pool();

		Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_TowerLevelUp)->second, 0);
	}

protected:
	TowerManager() = default;
	~TowerManager() = default; // 注意：当前没有在析构函数里 delete tower_list 中的指针（可按需添加清理逻辑）

private:
	// 内部保存的塔指针列表（拥有语义：TowerManager 在创建时 new 出对象）
	// 注意：如果你需要在退出时释放这些对象，建议在析构函数中遍历并 delete 它们。
	std::vector<Tower*> tower_list;

};

#endif // !_TOWER_MANAGER_H_
