#ifndef _AXEMAX_H_
#define _AXEMAX_H_

#include "tower.h"
#include "resources_manager.h"

// 斧手塔（AxemanTower）
// 说明：
// 跟弓手塔类似，这个类在构造函数里把斧手的精灵图和各个方向的动画帧绑定到 Animation 对象上，
// 并设置塔的大小、类型、射速和发射的子弹类型（斧头类）。
class AxemanTower : public Tower
{
public:
	AxemanTower() // 构造函数里只做资源和动画配置
	{
		// 从资源管理器里拿斧手的整张精灵表纹理
		static SDL_Texture* tex_axeman = ResourcesManager::instance()
			->get_texture_pool().find(ResID::Tex_Axeman)->second;

		// 定义不同方向上的站立帧序列
		static const std::vector<int> idx_list_idle_up = { 3, 4 };
		static const std::vector<int> idx_list_idle_down = { 0, 1 };
		static const std::vector<int> idx_list_idle_left = { 9, 10 };
		static const std::vector<int> idx_list_idle_right = { 6, 7 };
		// 定义不同方向上的开火帧序列
		static const std::vector<int> idx_list_fire_up = { 15, 16, 17 };
		static const std::vector<int> idx_list_fire_down = { 12, 13, 14 };
		static const std::vector<int> idx_list_fire_left = { 21, 22, 23 };
		static const std::vector<int> idx_list_fire_right = { 18, 19, 20 };

		// 把帧数据绑定到 Animation 对象上，注意这里的列数/行数是 3,8（与纹理布局相关）
		anim_idle_up.set_frame_data(tex_axeman, 3, 8, idx_list_idle_up);
		anim_idle_down.set_frame_data(tex_axeman, 3, 8, idx_list_idle_down);
		anim_idle_left.set_frame_data(tex_axeman, 3, 8, idx_list_idle_left);
		anim_idle_right.set_frame_data(tex_axeman, 3, 8, idx_list_idle_right);
		anim_fire_up.set_frame_data(tex_axeman, 3, 8, idx_list_fire_up);
		anim_fire_down.set_frame_data(tex_axeman, 3, 8, idx_list_fire_down);
		anim_fire_left.set_frame_data(tex_axeman, 3, 8, idx_list_fire_left);
		anim_fire_right.set_frame_data(tex_axeman, 3, 8, idx_list_fire_right);

		// 塔的渲染尺寸
		size.x = 48, size.y = 48;

		// 标记塔类型
		tower_type = TowerType::Axeman;

		// 射速和子弹类型（这里斧头可能是近战或短程飞行）
		fire_speed = 5;
		bullet_type = BulletType::Axe;
	}

	~AxemanTower() = default;
};


#endif // !_AXEMAX_H_
#pragma once
