#ifndef _SKELETON_ENEMY_H_
#define _SKELETON_ENEMY_H_

// 引入Enemy基类（所有敌人的通用功能都在这里，比如移动、受击、死亡判断等）
#include "enemy.h"
// 引入配置管理器（存储骷髅敌人的属性数据，比如血量、速度、伤害值等，从配置文件加载）
#include "config_manager.h"
// 引入资源管理器（存储骷髅敌人的图片资源，包括正常状态和被攻击时的半透明效果图片）
#include "resources_manager.h"

// 骷髅敌人类，继承自Enemy基类
// 特点：相比普通史莱姆，可能移动速度、血量等属性不同，动画帧和图片也不一样
class SkeletonEnemy : public Enemy
{
public:
	// 构造函数：初始化骷髅敌人的外观、动画、属性等所有信息
	SkeletonEnemy()
	{
		// 1. 获取游戏中所有加载好的图片资源池（相当于一个"相册集"，里面存着各种预加载的图片）
		// static修饰：这行代码只执行一次，避免重复获取资源池，提高效率
		static const ResourcesManager::TexturePool& texture_pool
			= ResourcesManager::instance()->get_texture_pool();

		// 从资源池里找到骷髅敌人的正常状态图片（平时移动的样子）
		static SDL_Texture* tex_skeleton = texture_pool.find(ResID::Tex_Skeleton)->second;
		// 从资源池里找到骷髅敌人的草图状态图片（被攻击时闪烁的半透明效果图片）
		static SDL_Texture* tex_skeleton_sketch = texture_pool.find(ResID::Tex_SkeletonSketch)->second;

		// 从配置管理器中获取骷髅敌人的属性模板（这些数据来自配置文件，比如血量多少、移动多快）
		static ConfigManager::EnemyTemplate& skeleton_template = ConfigManager::instance()->skeleton_template;

		// 2. 定义动画帧的编号列表（动画图片是一张包含多个小格子的大图，每个格子是一帧动画）
		// 向上移动时，按顺序播放编号5到9的格子（播放时像翻书一样动起来）
		static const std::vector<int> idx_list_up = { 5, 6, 7, 8, 9 };
		// 向下移动时，按顺序播放编号0到4的格子
		static const std::vector<int> idx_list_down = { 0, 1, 2, 3, 4 };
		// 向左移动时，按顺序播放编号15到19的格子
		static const std::vector<int> idx_list_left = { 15, 16, 17, 18, 19 };
		// 向右移动时，按顺序播放编号10到14的格子
		static const std::vector<int> idx_list_right = { 10, 11, 12, 13, 14 };

		// 3. 初始化向上移动的动画
		anim_up.set_loop(true); // 动画循环播放（移动时不会停）
		anim_up.set_interval(0.15); // 每帧播放0.15秒（数值越大动画越慢，这里移动速度中等）
		// 设置动画细节：用哪张图、图片每行有5个格子、总共有4行、用上面定义的向上移动的格子编号
		anim_up.set_frame_data(tex_skeleton, 5, 4, idx_list_up);

		// 初始化向下移动的动画（逻辑和向上相同，只是用的格子编号不同）
		anim_down.set_loop(true);
		anim_down.set_interval(0.15);
		anim_down.set_frame_data(tex_skeleton, 5, 4, idx_list_down);

		// 初始化向左移动的动画
		anim_left.set_loop(true);
		anim_left.set_interval(0.15);
		anim_left.set_frame_data(tex_skeleton, 5, 4, idx_list_left);

		// 初始化向右移动的动画
		anim_right.set_loop(true);
		anim_right.set_interval(0.15);
		anim_right.set_frame_data(tex_skeleton, 5, 4, idx_list_right);

		// 4. 初始化被攻击时的草图动画（和正常动画对应，但用的是半透明的草图图片）
		anim_up_sketch.set_loop(true);
		anim_up_sketch.set_interval(0.15);
		anim_up_sketch.set_frame_data(tex_skeleton_sketch, 5, 4, idx_list_up);

		anim_down_sketch.set_loop(true);
		anim_down_sketch.set_interval(0.15);
		anim_down_sketch.set_frame_data(tex_skeleton_sketch, 5, 4, idx_list_down);

		anim_left_sketch.set_loop(true);
		anim_left_sketch.set_interval(0.15);
		anim_left_sketch.set_frame_data(tex_skeleton_sketch, 5, 4, idx_list_left);

		anim_right_sketch.set_loop(true);
		anim_right_sketch.set_interval(0.15);
		anim_right_sketch.set_frame_data(tex_skeleton_sketch, 5, 4, idx_list_right);

		// 5. 从配置模板中读取属性，设置骷髅敌人的能力
		max_hp = skeleton_template.hp; // 最大血量（满血状态的值）
		max_speed = skeleton_template.speed; // 最大移动速度（跑多快）
		damage = skeleton_template.damage; // 打到基地时造成的伤害
		reward_ratio = skeleton_template.reward_ratio; // 被打败后给玩家的奖励比例（钱的多少）
		recover_interval = skeleton_template.recover_interval; // 治疗技能的间隔时间（多久回一次血，骷髅可能不用，但配置里有）
		recover_range = skeleton_template.recover_range; // 治疗范围（能给多大范围内的队友回血）
		recover_intensity = skeleton_template.recover_intensity; // 每次治疗的血量

		// 6. 设置骷髅敌人的显示大小（宽48像素，高48像素，和其他敌人一样大）
		size.x = 48, size.y = 48;

		// 7. 初始状态：刚生成时满血、满速度
		hp = max_hp;
		speed = max_speed;
	}

	// 析构函数：默认即可（不需要手动清理内存，因为没有额外申请的资源）
	~SkeletonEnemy() = default;

};

#endif // !_SKELETON_ENEMY_H_