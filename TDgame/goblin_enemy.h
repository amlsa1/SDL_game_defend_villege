#ifndef _GOBLIN_ENEMY_H_
#define _GOBLIN_ENEMY_H_

// 引入基类Enemy的定义（所有敌人的共同属性和行为都在这里）
#include "enemy.h"
// 引入配置管理器（用于获取地精的属性配置，比如血量、速度等）
#include "config_manager.h"
// 引入资源管理器（用于获取地精的图片资源）
#include "resources_manager.h"

// 地精敌人类，继承自Enemy基类
// 作用：实现地精这种敌人的具体特性（外观、动画、属性等）
class GoblinEnemy : public Enemy
{
public:
	// 构造函数：初始化地精的所有属性和动画
	GoblinEnemy()
	{
		// 1. 获取游戏的纹理资源池（里面存了所有加载好的图片）
		// static修饰：让这个变量只初始化一次，提高效率
		static const ResourcesManager::TexturePool& texture_pool
			= ResourcesManager::instance()->get_texture_pool();

		// 从资源池里找到地精的正常状态图片（走、跑等动画用）
		static SDL_Texture* tex_goblin = texture_pool.find(ResID::Tex_Goblin)->second;
		// 从资源池里找到地精的草图状态图片（被攻击时闪烁显示的效果）
		static SDL_Texture* tex_goblin_sketch = texture_pool.find(ResID::Tex_GoblinSketch)->second;

		// 获取地精的属性配置模板（从配置文件里读的，比如血量多少、速度多快）
		static ConfigManager::EnemyTemplate& goblin_template = ConfigManager::instance()->goblin_template;

		// 2. 定义动画帧的索引列表（图片上的小格子编号，按顺序播放就形成动画）
		// 向上走的动画帧编号
		static const std::vector<int> idx_list_up = { 5, 6, 7, 8, 9 };
		// 向下走的动画帧编号
		static const std::vector<int> idx_list_down = { 0, 1, 2, 3, 4 };
		// 向左走的动画帧编号
		static const std::vector<int> idx_list_left = { 15, 16, 17, 18, 19 };
		// 向右走的动画帧编号
		static const std::vector<int> idx_list_right = { 10, 11, 12, 13, 14 };

		// 3. 初始化向上走的动画
		anim_up.set_loop(true); // 动画循环播放（走起来不停）
		anim_up.set_interval(0.15); // 每帧播放0.15秒（数值越小动画越快）
		// 设置动画帧数据：用哪张图、图片每行有5个小格子、总共有4列、用哪些编号的格子
		anim_up.set_frame_data(tex_goblin, 5, 4, idx_list_up);

		// 初始化向下走的动画（和向上逻辑一样，只是用的帧编号不同）
		anim_down.set_loop(true);
		anim_down.set_interval(0.15);
		anim_down.set_frame_data(tex_goblin, 5, 4, idx_list_down);

		// 初始化向左走的动画
		anim_left.set_loop(true);
		anim_left.set_interval(0.15);
		anim_left.set_frame_data(tex_goblin, 5, 4, idx_list_left);

		// 初始化向右走的动画
		anim_right.set_loop(true);
		anim_right.set_interval(0.15);
		anim_right.set_frame_data(tex_goblin, 5, 4, idx_list_right);

		// 4. 初始化被攻击时的草图动画（和上面类似，但用的是草图图片）
		anim_up_sketch.set_loop(true);
		anim_up_sketch.set_interval(0.15);
		anim_up_sketch.set_frame_data(tex_goblin_sketch, 5, 4, idx_list_up);

		anim_down_sketch.set_loop(true);
		anim_down_sketch.set_interval(0.15);
		anim_down_sketch.set_frame_data(tex_goblin_sketch, 5, 4, idx_list_down);

		anim_left_sketch.set_loop(true);
		anim_left_sketch.set_interval(0.15);
		anim_left_sketch.set_frame_data(tex_goblin_sketch, 5, 4, idx_list_left);

		anim_right_sketch.set_loop(true);
		anim_right_sketch.set_interval(0.15);
		anim_right_sketch.set_frame_data(tex_goblin_sketch, 5, 4, idx_list_right);

		// 5. 从配置模板里读取地精的属性，赋值给成员变量
		max_hp = goblin_template.hp; // 最大血量
		max_speed = goblin_template.speed; // 最大移动速度
		damage = goblin_template.damage; // 对基地的伤害值
		reward_ratio = goblin_template.reward_ratio; // 被打败后给玩家的奖励比例
		recover_interval = goblin_template.recover_interval; // 回血技能的间隔时间（如果有的话）
		recover_range = goblin_template.recover_range; // 回血技能的范围
		recover_intensity = goblin_template.recover_intensity; // 每次回血的量

		// 6. 设置地精的显示大小（宽48像素，高48像素）
		size.x = 48, size.y = 48;

		// 7. 初始状态：血量满，速度为最大速度
		hp = max_hp;
		speed = max_speed;
	}

	// 析构函数：默认即可（因为没有手动分配的内存需要释放）
	~GoblinEnemy() = default;

};

#endif // !_GOBLIN_ENEMY_H_