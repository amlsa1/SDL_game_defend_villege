#ifndef _SLIM_ENEMY_H_
#define _SLIM_ENEMY_H_

// 引入Enemy基类头文件（所有敌人的通用功能都在这里实现，比如移动、受击、死亡判断等）
#include "enemy.h"
// 引入配置管理器头文件（用于读取史莱姆敌人的属性配置，如血量、速度等，数据来自配置文件）
#include "config_manager.h"
// 引入资源管理器头文件（用于获取史莱姆敌人的图片资源，包括正常状态和被攻击时的半透明草图）
#include "resources_manager.h"

// 史莱姆敌人类，继承自Enemy基类
// 功能：实现史莱姆敌人的特有属性和动画（和骷髅、哥布林等敌人的区别主要在外观和基础属性）
class SlimEnemy : public Enemy
{
public:
	// 构造函数：初始化史莱姆敌人的所有信息（外观、动画、属性等）
	SlimEnemy()
	{
		// 1. 获取资源管理器中所有预加载的图片资源池（相当于一个"图片仓库"，存放游戏中用到的所有图片）
		// static修饰：这行代码只会执行一次，避免重复获取资源池，提升性能
		static const ResourcesManager::TexturePool& texture_pool
			= ResourcesManager::instance()->get_texture_pool();

		// 从资源池里找到史莱姆的正常状态图片（平时移动、待机时显示的样子）
		static SDL_Texture* tex_slime = texture_pool.find(ResID::Tex_Slime)->second;
		// 从资源池里找到史莱姆的草图状态图片（被攻击时闪烁的半透明效果图片，用于受击反馈）
		static SDL_Texture* tex_slime_sketch = texture_pool.find(ResID::Tex_SlimeSketch)->second;

		// 从配置管理器中获取史莱姆的属性模板（这些数据在配置文件中定义，比如"史莱姆血量50、速度2"等）
		static ConfigManager::EnemyTemplate& slim_template = ConfigManager::instance()->slim_template;

		// 2. 定义动画帧的索引列表（动画图片是一张包含多个小格子的图集，每个格子是一帧动画）
		// 向上移动时，按顺序播放索引6到11的格子（播放时像翻书一样形成动画效果）
		static const std::vector<int> idx_list_up = { 6, 7, 8, 9, 10, 11 };
		// 向下移动时，按顺序播放索引0到5的格子
		static const std::vector<int> idx_list_down = { 0, 1, 2, 3, 4, 5 };
		// 向左移动时，按顺序播放索引18到23的格子
		static const std::vector<int> idx_list_left = { 18, 19, 20, 21, 22, 23 };
		// 向右移动时，按顺序播放索引12到17的格子
		static const std::vector<int> idx_list_right = { 12, 13, 14, 15, 16, 17 };

		// 3. 初始化向上移动的动画
		anim_up.set_loop(true); // 动画循环播放（移动时不会停止）
		anim_up.set_interval(0.1); // 每帧播放0.1秒（数值越小动画越快，这里史莱姆移动速度较快）
		// 设置动画数据：使用史莱姆正常图片、图集每行有6个格子、总共有4行、播放向上的帧索引列表
		anim_up.set_frame_data(tex_slime, 6, 4, idx_list_up);

		// 初始化向下移动的动画（逻辑和向上相同，只是用的帧索引不同）
		anim_down.set_loop(true);
		anim_down.set_interval(0.1);
		anim_down.set_frame_data(tex_slime, 6, 4, idx_list_down);

		// 初始化向左移动的动画
		anim_left.set_loop(true);
		anim_left.set_interval(0.1);
		anim_left.set_frame_data(tex_slime, 6, 4, idx_list_left);

		// 初始化向右移动的动画
		anim_right.set_loop(true);
		anim_right.set_interval(0.1);
		anim_right.set_frame_data(tex_slime, 6, 4, idx_list_right);

		// 4. 初始化被攻击时的草图动画（和正常动画对应，但用半透明的草图图片，显示受击效果）
		anim_up_sketch.set_loop(true);
		anim_up_sketch.set_interval(0.1);
		anim_up_sketch.set_frame_data(tex_slime_sketch, 6, 4, idx_list_up);

		anim_down_sketch.set_loop(true);
		anim_down_sketch.set_interval(0.1);
		anim_down_sketch.set_frame_data(tex_slime_sketch, 6, 4, idx_list_down);

		anim_left_sketch.set_loop(true);
		anim_left_sketch.set_interval(0.1);
		anim_left_sketch.set_frame_data(tex_slime_sketch, 6, 4, idx_list_left);

		anim_right_sketch.set_loop(true);
		anim_right_sketch.set_interval(0.1);
		anim_right_sketch.set_frame_data(tex_slime_sketch, 6, 4, idx_list_right);

		// 5. 从配置模板中读取属性，设置史莱姆的核心能力
		max_hp = slim_template.hp; // 最大血量（满血状态的值，比如配置里可能设为50）
		max_speed = slim_template.speed; // 最大移动速度（跑多快，比如配置里设为2.5）
		damage = slim_template.damage; // 打到基地时造成的伤害（比如配置里设为10）
		reward_ratio = slim_template.reward_ratio; // 被打败后给玩家的奖励比例（影响获得的金币数）
		recover_interval = slim_template.recover_interval; // 治疗技能的间隔时间（史莱姆可能没有治疗，这里只是预留）
		recover_range = slim_template.recover_range; // 治疗范围（同上，预留参数）
		recover_intensity = slim_template.recover_intensity; // 每次治疗的血量（预留参数）

		// 6. 设置史莱姆的显示大小（宽48像素，高48像素，和游戏中其他敌人保持一致的碰撞体积）
		size.x = 48, size.y = 48;

		// 7. 初始状态：刚生成时是满血、满速度状态
		hp = max_hp;
		speed = max_speed;
	}

	// 析构函数：使用默认实现（不需要手动清理资源，因为没有额外new出来的内存）
	~SlimEnemy() = default;

};

#endif // !_SLIM_ENEMY_H_