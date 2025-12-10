#ifndef _COIN_PROP_H_
#define _COIN_PROP_H_

#include "tile.h"
#include "timer.h"
#include "vector2.h"
#include "resources_manager.h"

#include <SDL.h>

// CoinProp: 表示地图上可拾取的金币道具（掉落物）
// 说明：
// - 这个类用于在敌人死亡或其他事件时生成一个金币道具，金币会做一个抛物/跳跃的动画，
//   然后停在地面上有一个小幅度上下摆动，最後在一段时间后消失。
// - 核心机制：使用两个 Timer 控制行为：
//     1) timer_jump：控制金币“跳出/抛出”这一瞬态动作，设置为一次性（one-shot），到时后
//        将 is_jumping 设为 false，金币进入静态摆动阶段。
//     2) timer_disappear：控制金币在一定时间后消失（无效），也是一次性，触发后将 is_valid 设为 false。
// - 运动学：
//     * 在抛出阶段（is_jumping == true）里，我们只在竖直方向施加重力来改变 velocity.y，模拟抛物过程。
//     * 抛出结束后（is_jumping == false），我们把 velocity.x 设为 0，竖直速度用一个正弦函数来模拟缓慢上下漂浮效果，
//       这样金币看起来像在地面上轻微跳动。
// - 大小与坐标：
//     * size 表示金币的像素尺寸，默认 {16,16}。
//     * position 是一个 Vector2，表示金币中心的坐标（像素）。渲染时把 Rect 的左上角设为 position - size/2。
// - 资源：渲染时从 ResourcesManager 的纹理池中取出 ResID::Tex_Coin 对应的纹理（注意：该类不负责加载纹理，依赖全局资源管理器）。
// - 生命周期：
//     * 新建 CoinProp 时会初始化跳跃定时器和消失定时器，并随机设置一个初始速度（水平 ±2*SIZE_TILE，竖直 -3*SIZE_TILE），
//       代表被弹出时向上且有水平分量。
//     * 在游戏循环中调用 on_update(delta) 推进物理和定时器；调用 on_render(renderer) 绘制当前状态。
//     * 当 timer_disappear 到期后 is_valid 被设为 false，外部容器在检测到 can_remove() 返回 true 时会删除该对象。

class CoinProp
{
public:
	// 构造函数：初始化计时器、初始速度等
	CoinProp()
	{
		// timer_jump 只触发一次：表示从抛出到落地/停止抛出的阶段结束
		timer_jump.set_one_shot(true);  //初始化只会跳一次
		timer_jump.set_wait_time(interval_jump); //初始化时间（秒）
		timer_jump.set_on_timeout(
			[&]()
			{
				// 当跳跃计时器到期后，金币不再处于抛出（跳跃）状态
				is_jumping = false; //设置是否跳跃
			});

		// timer_disappear 到期后金币应从游戏中移除
		timer_disappear.set_one_shot(true);
		timer_disappear.set_wait_time(interval_disappear);
		timer_disappear.set_on_timeout(
			[&]()
			{
				is_valid = false; // 标记为无效，外部会回收
			});

		// 随机水平速度（向左或向右），以及固定向上的初速度
		// 这里使用 SIZE_TILE（地图格子大小）作为速度基准，保证在不同地图缩放下视觉一致性
		velocity.x = (rand() % 2 ? 1 : -1) * 2 * SIZE_TILE;
		velocity.y = -3 * SIZE_TILE; // 初始向上速度（像素/秒）
	}

	~CoinProp() = default;

	// 设置金币位置（外部生成后会调用，例如在敌人死亡处生成）
	void set_position(const Vector2& position)
	{
		this->position = position;
	}

	// 获取位置（引用返回避免拷贝）
	const Vector2& get_position() const
	{
		return position;
	}

	// 获取尺寸
	const Vector2& get_size() const
	{
		return size;
	}

	// 主动标记为无效（例如被玩家拾取时调用）
	void make_invalid()
	{
		is_valid = false;
	}

	// 外部用于检测是否可删除（当 is_valid==false 时会被移除）
	bool can_remove()
	{
		return !is_valid;
	}

	// 在每帧更新中调用：推进定时器并更新位置
	// 参数 delta 为上一帧到当前帧的时间间隔（单位：秒）
	void on_update(double delta)
	{
		// 推进内部计时器
		timer_jump.on_update(delta);
		timer_disappear.on_update(delta);

		if (is_jumping)
		{
			// 在抛出阶段：只对垂直速度施加重力
			// velocity.y 随时间被重力加速（向下）
			velocity.y += gravity * delta;
		}
		else
		{
			// 在落地后的静态阶段：水平速度设为0，竖直速度用正弦模拟缓慢上下浮动
			velocity.x = 0;
			// SDL_GetTicks64() 返回毫秒，这里/1000.0 转为秒，然后乘以 4 控制速度频率，再乘以幅度 30
			velocity.y = sin(SDL_GetTicks64() / 1000.0 * 4) * 30;
		}

		// 根据速度更新位置（简单欧拉积分）
		position += velocity * delta;
	}

	// 绘制函数：把金币纹理绘制到屏幕上
	// 注意：绘制使用 position 作为中心点，所以需要将矩形左上角移动 size/2
	void on_render(SDL_Renderer* renderer)
	{
		// rect 是静态的模板矩形，后面设置 x,y 即可
		static SDL_Rect rect = { 0, 0, (int)size.x, (int)size.y };
		// 从全局资源管理器获得金币纹理（注意：ResourcesManager 管理纹理的生命周期）
		static SDL_Texture* tex_coin = ResourcesManager::instance()
			->get_texture_pool().find(ResID::Tex_Coin)->second;

		// 将 rect 的左上角设置为 position 的中心偏移
		rect.x = (int)(position.x - size.x / 2);
		rect.y = (int)(position.y - size.y / 2);

		// 复制纹理到渲染目标
		SDL_RenderCopy(renderer, tex_coin, nullptr, &rect);
	}

private:
	// 物理状态
	Vector2 position; // 位置（中心点，像素单位）
	Vector2 velocity; // 速度（像素/秒）

	// 两个定时器：跳跃计时器与消失计时器
	Timer timer_jump;  // 记录跳出来的时间（一次性定时器）
	Timer timer_disappear;  // 记录金币消失时间（一次性定时器）

	// 状态标记
	bool is_valid = true;  // 是否仍然有效（true 表示存在，false 表示应被移除或已被拾取）
	bool is_jumping = true;  // 当前是否处于抛出/跳跃阶段

	// 常量/参数（可以根据需要调整以改变效果）
	double gravity = 490;  // 重力加速度，像素/秒^2（用于抛物运动）
	double interval_jump = 0.75; // 跳跃阶段持续时间（秒），当 timer_jump 到期后进入漂浮阶段
	Vector2 size = { 16, 16 }; // 金币渲染尺寸（像素）
	double interval_disappear = 10; // 金币存在的总时长（秒），到期后自动消失

};

#endif // !_COIN_PROP_H_
