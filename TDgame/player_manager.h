#pragma once
#ifndef _PLAYER_MANAGER_H_
#define _PLAYER_MANAGER_H_

#include "tile.h"
#include "facing.h"
#include "vector2.h"
#include "manager.h"
#include "animation.h"
#include "coin_manager.h"
#include "enemy_manager.h"
#include "resources_manager.h"

#include <SDL.h>

// PlayerManager：负责玩家（主角）输入、移动、技能、拾取与渲染的单例类
// 口语化说明（逐段说明）：
// - 这个类是玩家行为的集中地：键盘输入会被 on_input() 捕获并设置移动/技能标志，
//   on_update() 根据这些标志来移动玩家、触发技能逻辑、处理与敌人/金币的碰撞，on_render() 则负责绘制玩家和技能特效。
// - 它使用 Animation 来管理不同朝向的站立/攻击以及技能特效的帧动画。
// - MP（魔力值）由 timer_auto_increase_mp 周期性恢复，释放技能会消耗 MP 并有冷却（timer_release_flash_cd）。
// - 注意：PlayerManager 不拥有 Enemy 或 Coin 对象的生命周期，它只通过管理器访问并与它们交互。
class PlayerManager : public Manager<PlayerManager>
{
	friend class Manager<PlayerManager>;

public:
	// 处理来自 SDL 的输入事件（键盘）
	// 口语说明：按下 WASD 会设置对应的移动布尔变量为 true，松开时设为 false。
	// J 键触发闪击（flash），K 键触发重击（impact）。这两个技能分别由 on_release_flash() 和 on_release_impact() 处理。
	void on_input(const SDL_Event& event)
	{
		switch (event.type)
		{
		case SDL_KEYDOWN:
			switch (event.key.keysym.sym)
			{
			case SDLK_a:
				is_move_left = true; // 开始向左移动
				break;
			case SDLK_d:
				is_move_right = true; // 开始向右移动
				break;
			case SDLK_w:
				is_move_up = true; // 开始向上移动
				break;
			case SDLK_s:
				is_move_down = true; // 开始向下移动
				break;
			case SDLK_j:
				on_release_flash(); // 释放闪击技能（瞬时范围伤害/碰撞判定）
				break;
			case SDLK_k:
				on_release_impact(); // 释放冲击/重击技能（高伤害并可能减速/控制敌人）
				break;
			default:
				break;
			}
			break;
		case SDL_KEYUP:
			switch (event.key.keysym.sym)
			{
			case SDLK_a:
				is_move_left = false; // 停止向左移动
				break;
			case SDLK_d:
				is_move_right = false; // 停止向右移动
				break;
			case SDLK_w:
				is_move_up = false; // 停止向上移动
				break;
			case SDLK_s:
				is_move_down = false; // 停止向下移动
				break;
			default:
				break;
			}
			break;
		default:
			break;
		}
	}

	// 每帧更新函数：移动、技能逻辑、碰撞、动画更新和 MP 恢复
	void on_update(double delta)
	{
		// 更新两个与 MP/技能有关的计时器
		timer_auto_increase_mp.on_update(delta); // 自动增长 MP 的定时器
		timer_release_flash_cd.on_update(delta); // 闪击技能的冷却计时器

		// 计算基于按键的运动方向向量：左右相减，向下向上相减，得到 (-1..1, -1..1)
		Vector2 direction =
			Vector2(is_move_right - is_move_left,
					is_move_down - is_move_up).normalize();
		// 速度向量 = 方向 * speed * SIZE_TILE（游戏内部速度单位使用 TILE 大小作为尺度）
		velocity = direction * speed * SIZE_TILE;

		// 如果当前没有在释放技能，则可以自由移动并更新朝向与闲置动画
		if (!is_releasing_flash && !is_releasing_impact)
		{
			// 基于速度积分更新位置
			position += velocity * delta;

			// 限制玩家不离开地图边界（从 ConfigManager 获取地图像素矩形）
			const SDL_Rect& rect_map = ConfigManager::instance()->rect_tile_map;
			if (position.x < rect_map.x) position.x = rect_map.x;
			if (position.x > rect_map.x + rect_map.w) position.x = rect_map.x + rect_map.w;
			if (position.y < rect_map.y) position.y = rect_map.y;
			if (position.y > rect_map.y + rect_map.h) position.y = rect_map.y + rect_map.h;

			// 根据当前速度决定朝向：优先考虑非零方向分量
			if (velocity.y > 0) facing = Facing::Down;
			if (velocity.y < 0) facing = Facing::Up;
			if (velocity.x > 0) facing = Facing::Right;
			if (velocity.x < 0) facing = Facing::Left;

			// 根据朝向切换闲置动画（此处把移动和 idle 共用，移动时也显示 idle 动画帧）
			switch (facing)
			{
			case Facing::Left:
				anim_current = &anim_idle_left;
				break;
			case Facing::Right:
				anim_current = &anim_idle_right;
				break;
			case Facing::Up:
				anim_current = &anim_idle_up;
				break;
			case Facing::Down:
				anim_current = &anim_idle_down;
				break;
			}
		}
		else
		{
			// 正在释放技能时，根据朝向选择对应的攻击/技能动画
			switch (facing)
			{
			case Facing::Left:
				anim_current = &anim_attack_left;
				break;
			case Facing::Right:
				anim_current = &anim_attack_right;
				break;
			case Facing::Up:
				anim_current = &anim_attack_up;
				break;
			case Facing::Down:
				anim_current = &anim_attack_down;
				break;
			}
		}

		// 更新当前人体动画帧
		anim_current->on_update(delta);

		// 如果正在释放闪击（flash），更新特效动画并对在范围内的敌人造成持续伤害
		if (is_releasing_flash)
		{
			anim_effect_flash_current->on_update(delta);

			EnemyManager::EnemyList& enemy_list
				= EnemyManager::instance()->get_enemy_list();
			for (Enemy* enemy : enemy_list)
			{
				if (enemy->can_remove())
					continue; // 跳过已经死亡或即将删除的敌人

				const Vector2& position = enemy->get_position();
				// 使用矩形命中检测：判断敌人的中心点是否在闪击命中矩形内
				if (position.x >= rect_hitbox_flash.x
					&& position.x <= rect_hitbox_flash.x + rect_hitbox_flash.w
					&& position.y >= rect_hitbox_flash.y
					&& position.y <= rect_hitbox_flash.y + rect_hitbox_flash.h)
				{
					// 闪击造成基于时间的伤害：normal_attack_damage * delta（使得伤害随帧时间独立）
					enemy->decrease_hp(ConfigManager::instance()->player_template.normal_attack_damage * delta);
				}
			}
		}

		// 如果正在释放冲击（impact），更新特效并对命中敌人造成技能伤害并减速
		if (is_releasing_impact)
		{
			anim_effect_impact_current->on_update(delta);

			EnemyManager::EnemyList& enemy_list
				= EnemyManager::instance()->get_enemy_list();
			for (Enemy* enemy : enemy_list)
			{
				if (enemy->can_remove())
					continue;

				const Vector2& size = enemy->get_size();
				const Vector2& position = enemy->get_position();
				// 矩形检测：判断敌人中心点是否落入冲击的命中矩形
				if (position.x >= rect_hitbox_impact.x
					&& position.x <= rect_hitbox_impact.x + rect_hitbox_impact.w
					&& position.y >= rect_hitbox_impact.y
					&& position.y <= rect_hitbox_impact.y + rect_hitbox_impact.h)
				{
					// 冲击造成技能定义的伤害（同样基于 delta 使伤害连贯）并触发敌人的减速效果
					enemy->decrease_hp(ConfigManager::instance()->player_template.skill_damage * delta);
					enemy->slow_down();
				}
			}
		}

		// 处理金币拾取逻辑：遍历 CoinManager 的掉落道具列表，检查玩家是否接触到某个 CoinProp
		CoinManager::CoinPropList& coin_prop_list = CoinManager::instance()->get_coin_prop_list();
		static const ResourcesManager::SoundPool& sound_pool = ResourcesManager::instance()->get_sound_pool();

		for (CoinProp* coin_prop : coin_prop_list)
		{
			if (coin_prop->can_remove())
				continue; // 跳过将被删除的道具

			const Vector2& pos_coin_prop = coin_prop->get_position();
			// 使用玩家的包围盒与道具点做点在矩形内检测（简单且高效）
			if (pos_coin_prop.x >= position.x - size.x / 2
				&& pos_coin_prop.x <= position.x + size.x / 2
				&& pos_coin_prop.y >= position.y - size.y / 2
				&& pos_coin_prop.y <= position.y + size.y / 2)
			{
				coin_prop->make_invalid(); // 标记道具被拾取（稍后会被管理器删除）
				CoinManager::instance()->increase_coin(10); // 增加固定金币数（可改为使用配置）

				// 播放拾取音效
				Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_Coin)->second, 0);
			}
		}
	}

	// 渲染玩家与当前技能特效（如果有）
	void on_render(SDL_Renderer* renderer)
	{
		static SDL_Point point;

		// 把玩家中心坐标转换成要传给 Animation 的左上角坐标
		point.x = (int)(position.x - size.x / 2);
		point.y = (int)(position.y - size.y / 2);
		anim_current->on_render(renderer, point);

		// 如果正在释放闪击，绘制闪击特效动画（特效的渲染位置使用 rect_hitbox_flash 的左上角）
		if (is_releasing_flash)
		{
			point.x = rect_hitbox_flash.x;
			point.y = rect_hitbox_flash.y;
			anim_effect_flash_current->on_render(renderer, point);
		}

		// 如果正在释放冲击，绘制冲击特效动画
		if (is_releasing_impact)
		{
			point.x = rect_hitbox_impact.x;
			point.y = rect_hitbox_impact.y;
			anim_effect_impact_current->on_render(renderer, point);
		}
	}

	// 返回当前 MP（魔力/技能点）值，用于 UI 显示
	double get_current_mp() const
	{
		return mp;
	}

protected:
	// 构造函数：配置定时器、从 ResourcesManager 获取纹理并设置动画帧、初始化位置/速度/尺寸等
	PlayerManager()
	{
		// 自动恢复 MP 的计时器：不停地（set_one_shot(false)）每 0.1 秒触发一次回调
		timer_auto_increase_mp.set_one_shot(false);
		timer_auto_increase_mp.set_wait_time(0.1);
		timer_auto_increase_mp.set_on_timeout(
			[&]()
			{
				double interval = ConfigManager::instance()->player_template.skill_interval;
				// 把技能冷却时间映射到 MP 增加速率：每 0.1 秒增加 100/(interval/0.1)
				mp = std::min(mp + 100 / (interval / 0.1), 100.0); // MP 上限为 100
			});

		// 闪击技能的冷却定时器：单次触发，等待技能间隔后允许释放
		timer_release_flash_cd.set_one_shot(true);
		timer_release_flash_cd.set_wait_time(
			ConfigManager::instance()->player_template.skill_interval);
		timer_release_flash_cd.set_on_timeout(
			[&]()
			{
				can_release_flash = true; // 冷却结束，允许再次释放闪击
			});

		// 取得资源池里的纹理（玩家精灵与特效贴图）
		const ResourcesManager::TexturePool& tex_pool
			= ResourcesManager::instance()->get_texture_pool();

		SDL_Texture* tex_player = tex_pool.find(ResID::Tex_Player)->second;

		// 配置玩家各种朝向的 idle（待机/行走）动画
		anim_idle_up.set_loop(true); anim_idle_up.set_interval(0.1);
		anim_idle_up.set_frame_data(tex_player, 4, 8, { 4, 5, 6, 7 });
		anim_idle_down.set_loop(true); anim_idle_down.set_interval(0.1);
		anim_idle_down.set_frame_data(tex_player, 4, 8, { 0, 1, 2, 3 });
		anim_idle_left.set_loop(true); anim_idle_left.set_interval(0.1);
		anim_idle_left.set_frame_data(tex_player, 4, 8, { 8, 9, 10, 11 });
		anim_idle_right.set_loop(true); anim_idle_right.set_interval(0.1);
		anim_idle_right.set_frame_data(tex_player, 4, 8, { 12, 13, 14, 15 });

		// 配置玩家释放技能/攻击时的人体动画（这里也被用于技能施放期间的主体显示）
		anim_attack_up.set_loop(true); anim_attack_up.set_interval(0.1);
		anim_attack_up.set_frame_data(tex_player, 4, 8, { 20, 21 });
		anim_attack_down.set_loop(true); anim_attack_down.set_interval(0.1);
		anim_attack_down.set_frame_data(tex_player, 4, 8, { 16, 17 });
		anim_attack_left.set_loop(true); anim_attack_left.set_interval(0.1);
		anim_attack_left.set_frame_data(tex_player, 4, 8, { 24, 25 });
		anim_attack_right.set_loop(true); anim_attack_right.set_interval(0.1);
		anim_attack_right.set_frame_data(tex_player, 4, 8, { 28, 29 });

		// 配置闪击特效动画（每个方向一组），并在动画结束时把 is_releasing_flash 置为 false
		anim_effect_flash_up.set_loop(false); anim_effect_flash_up.set_interval(0.1);
		anim_effect_flash_up.set_frame_data(tex_pool.find(ResID::Tex_EffectFlash_Up)->second, 5, 1, { 0, 1, 2, 3, 4 });
		anim_effect_flash_up.set_on_finished([&]() { is_releasing_flash = false; });
		anim_effect_flash_down.set_loop(false); anim_effect_flash_down.set_interval(0.1);
		anim_effect_flash_down.set_frame_data(tex_pool.find(ResID::Tex_EffectFlash_Down)->second, 5, 1, { 4, 3, 2, 1, 0 });
		anim_effect_flash_down.set_on_finished([&]() { is_releasing_flash = false; });
		anim_effect_flash_left.set_loop(false); anim_effect_flash_left.set_interval(0.1);
		anim_effect_flash_left.set_frame_data(tex_pool.find(ResID::Tex_EffectFlash_Left)->second, 1, 5, { 4, 3, 2, 1, 0 });
		anim_effect_flash_left.set_on_finished([&]() { is_releasing_flash = false; });
		anim_effect_flash_right.set_loop(false); anim_effect_flash_right.set_interval(0.1);
		anim_effect_flash_right.set_frame_data(tex_pool.find(ResID::Tex_EffectFlash_Right)->second, 1, 5, { 0, 1, 2, 3, 4 });
		anim_effect_flash_right.set_on_finished([&]() { is_releasing_flash = false; });

		// 配置冲击特效（impact）的动画，并在结束时把 is_releasing_impact 置为 false
		anim_effect_impact_up.set_loop(false); anim_effect_impact_up.set_interval(0.1);
		anim_effect_impact_up.set_frame_data(tex_pool.find(ResID::Tex_EffectImpact_Up)->second, 5, 1, { 0, 1, 2, 3, 4 });
		anim_effect_impact_up.set_on_finished([&]() { is_releasing_impact = false; });
		anim_effect_impact_down.set_loop(false); anim_effect_impact_down.set_interval(0.1);
		anim_effect_impact_down.set_frame_data(tex_pool.find(ResID::Tex_EffectImpact_Down)->second, 5, 1, { 4, 3, 2, 1, 0 });
		anim_effect_impact_down.set_on_finished([&]() { is_releasing_impact = false; });
		anim_effect_impact_left.set_loop(false); anim_effect_impact_left.set_interval(0.1);
		anim_effect_impact_left.set_frame_data(tex_pool.find(ResID::Tex_EffectImpact_Left)->second, 1, 5, { 4, 3, 2, 1, 0 });
		anim_effect_impact_left.set_on_finished([&]() { is_releasing_impact = false; });
		anim_effect_impact_right.set_loop(false); anim_effect_impact_right.set_interval(0.1);
		anim_effect_impact_right.set_frame_data(tex_pool.find(ResID::Tex_EffectImpact_Right)->second, 1, 5, { 0, 1, 2, 3, 4 });
		anim_effect_impact_right.set_on_finished([&]() { is_releasing_impact = false; });

		// 初始化玩家位置为地图中心
		const SDL_Rect& rect_map = ConfigManager::instance()->rect_tile_map;
		position.x = rect_map.x + rect_map.w / 2;
		position.y = rect_map.y + rect_map.h / 2;

		// 读取玩家速度配置
		speed = ConfigManager::instance()->player_template.speed;

		// 渲染尺寸，用于碰撞检测：这里是宽高 96 像素
		size.x = 96, size.y = 96;
	}

	~PlayerManager() = default;

private:
	// 下面是玩家状态与渲染/技能相关字段的注释说明
	Vector2 size; // 玩家占用的渲染/碰撞尺寸（像素）
	Vector2 position; // 玩家中心点坐标（像素）
	Vector2 velocity; // 当前瞬时速度向量（像素/秒）

	SDL_Rect rect_hitbox_flash = { 0 }; // 闪击技能的命中矩形（在释放时计算赋值）
	SDL_Rect rect_hitbox_impact = { 0 }; // 冲击技能的命中矩形

	double mp = 100; // 当前魔力值（0..100），用于释放高阶技能

	double speed = 0; // 移动速度基数（从配置读取）

	bool can_release_flash = true; // 闪击是否在冷却外，能否释放
	bool is_releasing_flash = false; // 是否当前正处于闪击释放状态
	bool is_releasing_impact = false; // 是否当前正处于冲击释放状态

	// 按键状态（用于连续移动）
	bool is_move_up = false;
	bool is_move_down = false;
	bool is_move_left = false;
	bool is_move_right = false;

	// 玩家主体的各种方向动画
	Animation anim_idle_up;
	Animation anim_idle_down;
	Animation anim_idle_left;
	Animation anim_idle_right;
	Animation anim_attack_up;
	Animation anim_attack_down;
	Animation anim_attack_left;
	Animation anim_attack_right;
	Animation* anim_current = &anim_idle_right; // 当前正在播放的动画

	// 闪击特效动画（四个方向）
	Animation anim_effect_flash_up;
	Animation anim_effect_flash_down;
	Animation anim_effect_flash_left;
	Animation anim_effect_flash_right;
	Animation* anim_effect_flash_current = nullptr; // 当前播放的闪击特效动画

	// 冲击特效动画（四个方向）
	Animation anim_effect_impact_up;
	Animation anim_effect_impact_down;
	Animation anim_effect_impact_left;
	Animation anim_effect_impact_right;
	Animation* anim_effect_impact_current = nullptr; // 当前播放的冲击特效动画

	// 定时器：技能冷却与 MP 自动恢复
	Timer timer_release_flash_cd; // 闪击技能冷却计时器
	Timer timer_auto_increase_mp; // MP 自动增长计时器

	Facing facing = Facing::Left; // 玩家当前朝向

private:
	// 释放闪击技能的实现
	// 口语化说明：
	// - 先检查冷却与当前状态，不能在冷却或已在释放中时再次释放。
	// - 根据朝向计算命中矩形 rect_hitbox_flash（长条或竖条），设置对应的特效动画，重置动画并开始播放。
	// - 将 is_releasing_flash 设为 true，重启冷却计时器，并播放音效。
	void on_release_flash()
	{
		if (!can_release_flash || is_releasing_flash)
			return;

		switch (facing)
		{
		case Facing::Left:
			anim_effect_flash_current = &anim_effect_flash_left;
			rect_hitbox_flash.x = (int)(position.x - size.x / 2 - 300);
			rect_hitbox_flash.y = (int)(position.y - 68 / 2);
			rect_hitbox_flash.w = 300, rect_hitbox_flash.h = 68;
			break;
		case Facing::Right:
			anim_effect_flash_current = &anim_effect_flash_right;
			rect_hitbox_flash.x = (int)(position.x + size.x / 2);
			rect_hitbox_flash.y = (int)(position.y - 68 / 2);
			rect_hitbox_flash.w = 300, rect_hitbox_flash.h = 68;
			break;
		case Facing::Up:
			anim_effect_flash_current = &anim_effect_flash_up;
			rect_hitbox_flash.x = (int)(position.x - 68 / 2);
			rect_hitbox_flash.y = (int)(position.y - size.x / 2 - 300);
			rect_hitbox_flash.w = 68, rect_hitbox_flash.h = 300;
			break;
		case Facing::Down:
			anim_effect_flash_current = &anim_effect_flash_down;
			rect_hitbox_flash.x = (int)(position.x - 68 / 2);
			rect_hitbox_flash.y = (int)(position.y + size.x / 2);
			rect_hitbox_flash.w = 68, rect_hitbox_flash.h = 300;
			break;
		}

		// 标记进入释放状态并重置动画
		is_releasing_flash = true;
		anim_effect_flash_current->reset();
		// 进入冷却：不能立即再次释放
		timer_release_flash_cd.restart();

		static const ResourcesManager::SoundPool& sound_pool
			= ResourcesManager::instance()->get_sound_pool();

		// 播放闪击音效
		Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_Flash)->second, 0);
	}

	// 释放冲击技能的实现（高伤害，消耗全部 MP 并重置 MP）
	// 口语化说明：
	// - 需要 MP>=100 并且当前不在释放中才允许释放。
	// - 根据朝向设置短而粗的命中矩形 rect_hitbox_impact 与对应的特效动画，重置并播放动画。
	// - 把 MP 置为 0，播放音效，并把 is_releasing_impact 标记为 true。
	void on_release_impact()
	{
		if (mp < 100 || is_releasing_impact)
			return;

		switch (facing)
		{
		case Facing::Left:
			anim_effect_impact_current = &anim_effect_impact_left;
			rect_hitbox_impact.x = (int)(position.x - size.x / 2 - 60);
			rect_hitbox_impact.y = (int)(position.y - 140 / 2);
			rect_hitbox_impact.w = 60, rect_hitbox_impact.h = 140;
			break;
		case Facing::Right:
			anim_effect_impact_current = &anim_effect_impact_right;
			rect_hitbox_impact.x = (int)(position.x + size.x / 2);
			rect_hitbox_impact.y = (int)(position.y - 140 / 2);
			rect_hitbox_impact.w = 60, rect_hitbox_impact.h = 140;
			break;
		case Facing::Up:
			anim_effect_impact_current = &anim_effect_impact_up;
			rect_hitbox_impact.x = (int)(position.x - 140 / 2);
			rect_hitbox_impact.y = (int)(position.y - size.x / 2 - 60);
			rect_hitbox_impact.w = 140, rect_hitbox_impact.h = 60;
			break;
		case Facing::Down:
			anim_effect_impact_current = &anim_effect_impact_down;
			rect_hitbox_impact.x = (int)(position.x - 140 / 2);
			rect_hitbox_impact.y = (int)(position.y + size.x / 2);
			rect_hitbox_impact.w = 140, rect_hitbox_impact.h = 60;
			break;
		}

		// 消耗全部 MP 并进入释放状态
		mp = 0;
		is_releasing_impact = true;
		anim_effect_impact_current->reset();

		static const ResourcesManager::SoundPool& sound_pool
			= ResourcesManager::instance()->get_sound_pool();

		// 播放冲击音效
		Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_Impact)->second, 0);
	}

};

#endif // !_PLAYER_MANAGER_H_
