#ifndef _GOBLIN_PRIEST_ENEMY_H_
#define _GOBLIN_PRIEST_ENEMY_H_

// 引入Enemy基类（所有敌人的共同功能都在这里，比如移动、受击等）
#include "enemy.h"
// 引入配置管理器（存着地精牧师的属性数据，比如血量、治疗能力等）
#include "config_manager.h"
// 引入资源管理器（存着地精牧师的图片资源，走路、被打时的样子）
#include "resources_manager.h"

// 地精牧师敌人类，继承自Enemy基类
// 特点：和普通地精不同，它会给周围的敌人回血（治疗技能）
class GoblinPriestEnemy : public Enemy
{
public:
	// 构造函数：初始化地精牧师的所有信息（外观、动画、属性、技能等）
	GoblinPriestEnemy()
	{
		// 1. 拿到游戏里所有加载好的图片资源池（就像一个相册，里面有各种图片）
		// static修饰：这行代码只执行一次，提高效率
		static const ResourcesManager::TexturePool& texture_pool
			= ResourcesManager::instance()->get_texture_pool();

		// 从资源池里找到地精牧师的正常状态图片（平时走路的样子）
		static SDL_Texture* tex_goblin_priest = texture_pool.find(ResID::Tex_GoblinPriest)->second;
		// 从资源池里找到地精牧师的草图状态图片（被攻击时闪烁的半透明效果）
		static SDL_Texture* tex_goblin_priest_sketch = texture_pool.find(ResID::Tex_GoblinPriestSketch)->second;

		// 拿到地精牧师的属性配置模板（从配置文件里读的，比如血量多少、治疗范围多大）
		static ConfigManager::EnemyTemplate& goblin_priest_template = ConfigManager::instance()->goblin_priest_template;

		// 2. 定义动画帧的编号列表（图片是一张包含多个小格子的图，每个格子是一帧动画）
		// 向上走的动画用哪些格子（编号5到9的格子按顺序播放，就像翻书一样动起来）
		static const std::vector<int> idx_list_up = { 5, 6, 7, 8, 9 };
		// 向下走的动画用哪些格子
		static const std::vector<int> idx_list_down = { 0, 1, 2, 3, 4 };
		// 向左走的动画用哪些格子
		static const std::vector<int> idx_list_left = { 15, 16, 17, 18, 19 };
		// 向右走的动画用哪些格子
		static const std::vector<int> idx_list_right = { 10, 11, 12, 13, 14 };

		// 3. 初始化向上走的动画
		anim_up.set_loop(true); // 动画循环播放（一直走不会停）
		anim_up.set_interval(0.15); // 每帧播放0.15秒（数值越小动画越快，这里走得比较慢）
		// 设置动画细节：用哪张图、图片每行有5个格子、总共有4行、用上面定义的向上走的格子编号
		anim_up.set_frame_data(tex_goblin_priest, 5, 4, idx_list_up);

		// 初始化向下走的动画（和向上逻辑一样，只是用的格子编号不同）
		anim_down.set_loop(true);
		anim_down.set_interval(0.15);
		anim_down.set_frame_data(tex_goblin_priest, 5, 4, idx_list_down);

		// 初始化向左走的动画
		anim_left.set_loop(true);
		anim_left.set_interval(0.15);
		anim_left.set_frame_data(tex_goblin_priest, 5, 4, idx_list_left);

		// 初始化向右走的动画
		anim_right.set_loop(true);
		anim_right.set_interval(0.15);
		anim_right.set_frame_data(tex_goblin_priest, 5, 4, idx_list_right);

		// 4. 初始化被攻击时的草图动画（和上面的正常动画对应，但用的是草图图片）
		anim_up_sketch.set_loop(true);
		anim_up_sketch.set_interval(0.15);
		anim_up_sketch.set_frame_data(tex_goblin_priest_sketch, 5, 4, idx_list_up);

		anim_down_sketch.set_loop(true);
		anim_down_sketch.set_interval(0.15);
		anim_down_sketch.set_frame_data(tex_goblin_priest_sketch, 5, 4, idx_list_down);

		anim_left_sketch.set_loop(true);
		anim_left_sketch.set_interval(0.15);
		anim_left_sketch.set_frame_data(tex_goblin_priest_sketch, 5, 4, idx_list_left);

		anim_right_sketch.set_loop(true);
		anim_right_sketch.set_interval(0.15);
		anim_right_sketch.set_frame_data(tex_goblin_priest_sketch, 5, 4, idx_list_right);

		// 5. 从配置模板里读取属性，设置地精牧师的能力
		max_hp = goblin_priest_template.hp; // 最大血量（满血状态的值）
		max_speed = goblin_priest_template.speed; // 最大移动速度（跑多快）
		damage = goblin_priest_template.damage; // 打到基地时造成的伤害
		reward_ratio = goblin_priest_template.reward_ratio; // 被打败后给玩家的奖励比例（钱多少）
		recover_interval = goblin_priest_template.recover_interval; // 治疗技能的间隔时间（多久回一次血）
		recover_range = goblin_priest_template.recover_range; // 治疗范围（能给多大范围内的队友回血）
		recover_intensity = goblin_priest_template.recover_intensity; // 每次治疗的血量（回多少血）

		// 6. 设置地精牧师的显示大小（宽48像素，高48像素，和其他敌人一样大）
		size.x = 48, size.y = 48;

		// 7. 初始状态：刚出来时满血、满速度
		hp = max_hp;
		speed = max_speed;

		// 8. 设置治疗技能的计时器：每隔recover_interval时间触发一次治疗（比如2秒一次）
		timer_skill.set_wait_time(recover_interval);
	}

	// 析构函数：默认即可（因为没有手动申请的内存需要释放）
	~GoblinPriestEnemy() = default;

};

#endif // !_GOBLIN_PRIEST_ENEMY_H_