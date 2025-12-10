#ifndef _ARCHER_TOWER_H_
#define _ARCHER_TOWER_H_

#include "tower.h"
#include "resources_manager.h"

// 弓手塔（ArcherTower）
// 说明：
// 这是具体的塔类，继承自 Tower。构造函数里设置了动画帧数据、大小、塔类型、射速和子弹类型。
// 我把每一步都写明白：哪张贴图被用，哪些帧是站立（朝四个方向），哪些帧是开火动画，
// 最后还设置了塔的物理大小和开火相关的参数。
class ArcherTower : public Tower
{
public:  // 构造函数里拿资源并配置动画、参数
	ArcherTower()
	{
		// 从资源管理器获取弓手的精灵图（整张贴图，包含所有方向和帧）
		static SDL_Texture* tex_archer = ResourcesManager::instance()
			->get_texture_pool().find(ResID::Tex_Archer)->second;

		// 下面这些向量保存的是精灵表中每种动作对应帧的索引（索引是按整张图的帧编号）
		// idle 表示站立/待机动画（不同方向对应不同帧序列）
		static const std::vector<int> idx_list_idle_up = { 3, 4 };
		static const std::vector<int> idx_list_idle_down = { 0, 1 };
		static const std::vector<int> idx_list_idle_left = { 6, 7 };
		static const std::vector<int> idx_list_idle_right = { 9, 10 };
		// fire 表示开火动作帧（通常是一个短动画序列）
		static const std::vector<int> idx_list_fire_up = { 15, 16, 17 };
		static const std::vector<int> idx_list_fire_down = { 12, 13, 14 };
		static const std::vector<int> idx_list_fire_left = { 18, 19, 20 };
		static const std::vector<int> idx_list_fire_right = { 21, 22, 23 };

		// 把帧数据与对应的 Animation 对象绑定起来：参数是 (texture, cols, rows, index_list)
		// 这里的 3,8 是表格维度（按项目的精灵表排布），注意这个值要和纹理实际帧布局一致
		anim_idle_up.set_frame_data(tex_archer, 3, 8, idx_list_idle_up);
		anim_idle_down.set_frame_data(tex_archer, 3, 8, idx_list_idle_down);
		anim_idle_left.set_frame_data(tex_archer, 3, 8, idx_list_idle_left);
		anim_idle_right.set_frame_data(tex_archer, 3, 8, idx_list_idle_right);
		anim_fire_up.set_frame_data(tex_archer, 3, 8, idx_list_fire_up);
		anim_fire_down.set_frame_data(tex_archer, 3, 8, idx_list_fire_down);
		anim_fire_left.set_frame_data(tex_archer, 3, 8, idx_list_fire_left);
		anim_fire_right.set_frame_data(tex_archer, 3, 8, idx_list_fire_right);

		// 塔的渲染尺寸（像素）——这里是 48x48，表示绘制时使用的宽高
		size.x = 48, size.y = 48;

		// 标记这是弓手塔（用于配置和查表）
		tower_type = TowerType::Archer;

		// 设置射速（影响发射间隔的计算）和子弹类型
		fire_speed = 6; // 这个值和 Bullet 的速度计算有关，通常越大弹道越快
		bullet_type = BulletType::Arrow; // 弓手发射箭矢
	}

	~ArcherTower() = default;

};

#endif // !_ARCHER_TOWER_H_
