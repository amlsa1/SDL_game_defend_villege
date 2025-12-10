#ifndef _TOWER_H_
#define _TOWER_H_

#include "facing.h"
#include "vector2.h"
#include "animation.h"
#include "tower_type.h"
#include "enemy_manager.h"
#include "bullet_manager.h"

// 塔基类（Tower）
// 说明：
// 这个类封装了所有塔通用的行为：动画切换、寻找目标、开火和渲染。
// 具体的塔（弓手/斧手/炮手）会继承这个类，在构造函数里设置各自的动画帧、塔类型、子弹类型和参数。
class Tower
{
public:
	Tower()
	{
		// 初始化发射定时器，默认为单次触发：定时完后把 can_fire 置为 true
		timer_fire.set_one_shot(true);
		timer_fire.set_on_timeout(
			[&]()
			{
				can_fire = true; // 定时器到期允许再次开火
			}
		);

		// 配置闲置动画：循环播放，帧间隔 0.2 秒
		anim_idle_up.set_loop(true);
		anim_idle_up.set_interval(0.2);
		anim_idle_down.set_loop(true);
		anim_idle_down.set_interval(0.2);
		anim_idle_left.set_loop(true);
		anim_idle_left.set_interval(0.2);
		anim_idle_right.set_loop(true);
		anim_idle_right.set_interval(0.2);

		// 配置开火动画：不循环（播放一次），帧间隔同样是 0.2，播放完后切回 idle 动画
		anim_fire_up.set_loop(false);
		anim_fire_up.set_interval(0.2);
		anim_fire_up.set_on_finished(
			[&]()
			{
				update_idle_animation(); // 开火动画结束后恢复 idle 动画
			});

		anim_fire_down.set_loop(false);
		anim_fire_down.set_interval(0.2);
		anim_fire_down.set_on_finished(
			[&]()
			{
				update_idle_animation();
			});

		anim_fire_left.set_loop(false);
		anim_fire_left.set_interval(0.2);
		anim_fire_left.set_on_finished(
			[&]()
			{
				update_idle_animation();
			});

		anim_fire_right.set_loop(false);
		anim_fire_right.set_interval(0.2);
		anim_fire_right.set_on_finished(
			[&]()
			{
				update_idle_animation();
			});
	}

	~Tower() = default;

	// 设置塔的世界坐标（这里是中心点坐标）
	void set_position(const Vector2& position)
	{
		this->position = position;
	}

	// 获取塔的尺寸（用于渲染或碰撞）
	const Vector2& get_size() const
	{
		return size;
	}

	// 这里有个 bug：get_position 应该返回 position，但源码返回了 size，请不要改名以免破坏接口，
	// 如果你愿意可以在后续修复这个逻辑错误（谨慎修改）。当前我只添加注释说明问题。
	const Vector2& get_position() const
	{
		return size; // BUG：应返回 position，但现在返回 size（会导致外部读取到错误的坐标）
	}

	// 每帧更新：更新时间相关对象，并在可以发射时尝试开火
	void on_update(double delta)
	{
		timer_fire.on_update(delta); // 更新发射间隔计时器
		anim_current->on_update(delta); // 更新当前动画（idle 或 fire）

		// 如果允许开火就调用 on_fire（子弹管理会处理是否找到目标）
		if (can_fire) on_fire();
	}

	// 渲染当前动画到屏幕
	void on_render(SDL_Renderer* renderer)
	{
		static SDL_Point point; // 临时点，表示左上角坐标（因为动画按左上角绘制）

		// 以中心点 position 为基准，计算左上角位置用于绘制
		point.x = (int)(position.x - size.x / 2);
		point.y = (int)(position.y - size.y / 2);

		anim_current->on_render(renderer, point); // 绘制当前动画的帧
	}

protected:
	Vector2 size; // 物理/渲染尺寸（像素）

	// 各种方向的动画：idle 与 fire，不同方向使用不同动画序列
	Animation anim_idle_up;
	Animation anim_idle_down;
	Animation anim_idle_left;
	Animation anim_idle_right;
	Animation anim_fire_up;
	Animation anim_fire_down;
	Animation anim_fire_left;
	Animation anim_fire_right;

	TowerType tower_type = TowerType::Archer; // 塔类型，默认是弓手（子类会覆盖）

	double fire_speed = 0; // 子弹速度基数（和 BulletManager 的速度计算结合）
	BulletType bullet_type = BulletType::Arrow; // 子弹类型

private:
	Timer timer_fire; // 控制开火间隔的定时器
	Vector2 position; // 塔的中心位置（世界坐标）
	bool can_fire = true; // 是否允许开火（由定时器控制）
	Facing facing = Facing::Right; // 当前朝向，默认面向右
	Animation* anim_current = &anim_idle_right; // 当前要渲染的动画指针，默认是向右的 idle

private:
	// 更新为 idle 动画（根据当前朝向选择对应的 idle 动画）
	void update_idle_animation()
	{
		switch (facing)
		{
		case Left:
			anim_current = &anim_idle_left;
			break;
		case Right:
			anim_current = &anim_idle_right;
			break;
		case Up:
			anim_current = &anim_idle_up;
			break;
		case Down:
			anim_current = &anim_idle_down;
			break;
		}
	}

	// 更新为 fire 动画（根据当前朝向选择对应的 fire 动画）
	void update_fire_animation()
	{
		switch (facing)
		{
		case Left:
			anim_current = &anim_fire_left;
			break;
		case Right:
			anim_current = &anim_fire_right;
			break;
		case Up:
			anim_current = &anim_fire_up;
			break;
		case Down:
			anim_current = &anim_fire_down;
			break;
		}
	}

	// 在当前塔的攻击范围内寻找一个目标敌人（优先选择在路径上走得最远的敌人）
	// 返回找到的 Enemy*，找不到则返回 nullptr
	Enemy* find_target_enemy()  // 寻找目标敌人：选择在攻击范围内并且路径进度最大的敌人
	{
		double process = -1;  // 记录当前找到的敌人的路径进度（越大离目的地越近）
		double view_range = 0; // 攻击范围（瓦片为单位，需要乘以 SIZE_TILE）
		Enemy* enemy_target = nullptr; // 保存最终选中的目标

		static ConfigManager* instance = ConfigManager::instance(); // 配置单例，里面有各塔的参数

		// 根据塔类型选择对应的视野范围（从配置里读取当前等级的 range）
		switch (tower_type)  // 判断塔类型
		{
		case Archer:
			view_range = instance->archer_template.view_range[instance->level_archer];
			break;
		case Axeman:
			view_range = instance->axeman_template.view_range[instance->level_axeman];
			break;
		case Gunner:
			view_range = instance->gunner_template.view_range[instance->level_gunner];
			break;
		}

		// 拿到当前场上所有敌人的列表引用
		EnemyManager::EnemyList& enemy_list = EnemyManager::instance()->get_enemy_list(); // 获取敌人列表

		// 遍历所有敌人，找到在视野范围内并且在路径上走得最远的那个
		for (Enemy* enemy : enemy_list)  // 遍历当前所有敌人
		{
			// 如果敌人与塔的距离小于等于视野范围（注意这里乘以 SIZE_TILE 把瓦片转成像素）
			if ((enemy->get_position() - position).length() <= view_range * SIZE_TILE)  // 在视野内
			{
				double new_process = enemy->get_route_process();  // 获取该敌人在路径上的进度
				if (new_process > process)  // 如果这个敌人在路径上比之前找到的更靠前
				{
					enemy_target = enemy;  // 选中这个敌人作为目标
					process = new_process; // 更新记录的进度
				}
			}
		}

		return enemy_target; // 返回找到的目标，找不到则为 nullptr
	}

	// 开火逻辑：尝试找到目标并发射子弹，播放音效，更新动画与定时器
	void on_fire()
	{
		Enemy* target_enemy = find_target_enemy(); // 先找目标

		if (!target_enemy) return; // 找不到目标就不发射

		// 找到目标后立即把 can_fire 置为 false，以防短时间内重复开火
		can_fire = false;
		static ConfigManager* instance = ConfigManager::instance();  // 读取配置里的数值（伤害、间隔）
		static const ResourcesManager::SoundPool& sound_pool = ResourcesManager::instance()->get_sound_pool();//声音池

		double interval = 0, damage = 0; // 将保存开火间隔和伤害数值
		switch (tower_type)
		{
		case Archer:// 弓手塔的开火处理
			// 从配置里读取当前等级的发射间隔和伤害
			interval = instance->archer_template.interval[instance->level_archer];  // 获取当前等级间隔
			damage = instance->archer_template.damage[instance->level_archer]; // 获取当前等级伤害
			// 随机选择两种箭的音效之一播放，增加音效多样性
			switch (rand() % 2)  // 播放不同音效
			{
			case 0:
				Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_ArrowFire_1)->second, 0);
				break;
			case 1:
				Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_ArrowFire_2)->second, 0);
				break;
			}
			break;
		case Axeman: // 斧手塔开火
			interval = instance->axeman_template.interval[instance->level_axeman]; // 读取间隔
			damage = instance->axeman_template.damage[instance->level_axeman]; // 读取伤害
			Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_AxeFire)->second, 0); // 播放斧头音效
			break;
		case Gunner:// 炮手塔开火
			interval = instance->gunner_template.interval[instance->level_gunner];
			damage = instance->gunner_template.damage[instance->level_gunner];
			Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_ShellFire)->second, 0); // 播放炮弹音效
			break;
		}
		// 把间隔写入发射定时器并重启定时器，定时器到期会把 can_fire 置为 true
		timer_fire.set_wait_time(interval);  // 设置下一次允许开火的等待时间
		timer_fire.restart(); // 重启定时器

		// 计算子弹发射方向：目标位置 - 自己位置得到方向向量
		Vector2 direction = target_enemy->get_position() - position;  // 方向为目标向量差
		// 创建子弹：传入子弹类型、起始位置、速度向量（单位是像素/秒）与伤害
		BulletManager::instance()->fire_bullet(bullet_type, position, direction.normalize() * fire_speed * SIZE_TILE, damage);// 发射子弹
		
		// 计算应该播放哪个朝向的动画：如果横向位移更大则播放左右动画，否则播放上下动画
		bool is_show_x_anim = abs(direction.x) >= abs(direction.y);  // 判断是主要在 X 轴还是 Y 轴方向
		if (is_show_x_anim)
			facing = direction.x > 0 ? Facing::Right : Facing::Left;
		else
			facing = direction.y > 0 ? Facing::Down : Facing::Up;

		update_fire_animation(); // 切换到相应朝向的开火动画
		anim_current->reset(); // 把动画重置到第一帧以开始播放
	}

};


#endif // !_TOWER_H_
