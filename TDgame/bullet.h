#pragma once
#ifndef _BULLET_H_
#define _BULLET_H_

// 引入向量类（用于表示位置、速度等2D坐标相关数据）
#include "vector2.h"
// 引入敌人类（子弹需要与敌人发生碰撞交互）
#include "enemy.h"
// 引入动画类（子弹飞行、爆炸等效果需要动画展示）
#include "animation.h"
// 引入配置管理器（用于获取地图边界等配置数据）
#include "config_manager.h"

// 子弹基类：所有具体子弹（如弓箭、斧头、炮弹）的通用功能都在这里实现
// 作用：统一管理子弹的基本属性（位置、速度、伤害等）和行为（飞行、碰撞、渲染等）
class Bullet
{
public:
	// 默认构造函数：创建子弹对象时自动调用，初始化默认状态
	Bullet() = default;
	// 默认析构函数：销毁子弹对象时自动调用，无需额外清理工作
	~Bullet() = default;

	// 设置子弹的飞行速度（包括方向和快慢）
	// 参数：velocity - 2D向量，x分量是水平速度，y分量是垂直速度（正数向右/下，负数向左/上）
	void set_velocity(const Vector2& velocity)  //设置飞行速度
	{
		this->velocity = velocity;  //把传入的速度值存到当前子弹的velocity变量里

		if (can_rotated)  //如果当前子弹允许旋转（比如弓箭需要朝向飞行方向）
		{
			// 用反正切函数计算速度向量的弧度（数学上用于求角度的方法）
			double randian = std::atan2(velocity.y, velocity.x);  //弧度
			// 把弧度转换成角度（游戏里渲染旋转通常用角度）
			angle_anim_rotated = randian * 180 / 3.14159265; //弧度求角度
		}
	}

	// 设置子弹的初始位置（通常是发射者的位置，比如塔的位置）
	// 参数：position - 2D向量，表示子弹开始飞行的坐标
	void set_position(const Vector2& position)  //从哪里开始飞
	{
		this->position = position;  //把传入的位置存到当前子弹的position变量里
	}

	// 设置子弹击中目标时造成的伤害值
	// 参数：damage - 伤害数值（比如弓箭造成10点伤害）
	void set_damage(double damage)  //设置伤害
	{
		this->damage = damage;  //把伤害值存到当前子弹的damage变量里
	}

	// 获取子弹的碰撞体积大小（用于检测是否击中敌人）
	// 返回：Vector2类型，x是宽度，y是高度（比如48x48像素）
	const Vector2& get_size() const  //获取碰撞
	{
		return size;
	}

	// 获取子弹当前的位置（用于更新位置、检测碰撞、渲染等）
	// 返回：当前位置的2D向量
	const Vector2& get_position() const  //获取位置
	{
		return position;
	}

	// 获取子弹的伤害值（敌人被击中时会用到这个值扣血）
	// 返回：伤害数值
	double get_damage() const  //获取伤害
	{
		return damage;
	}

	// 获取子弹的伤害范围（用于范围伤害，比如炮弹爆炸会伤到周围敌人）
	// 返回：范围半径（-1表示没有范围伤害，只有单体伤害）
	double get_damage_range() const  //获取伤害范围
	{
		return damage_range;
	}

	// 禁用子弹的碰撞功能（比如炮弹爆炸后不再碰撞其他敌人）
	void disable_collide()  //禁用碰撞
	{
		is_collisional = false;  //把碰撞开关设为false
	}

	// 检查子弹是否还能发生碰撞（用于判断是否需要检测碰撞）
	// 返回：true表示可以碰撞，false表示已禁用
	bool can_collide() const   //能否碰撞
	{
		return is_collisional;
	}

	// 让子弹失效（不再飞行、不再渲染、等待被删除）
	void make_invalid()  //子弹能否生效
	{
		is_valid = false;  //标记为无效
		is_collisional = false;  //同时禁用碰撞
	}

	// 检查子弹是否可以被删除（用于子弹管理器清理无效子弹）
	// 返回：true表示可以删除（已失效），false表示还在生效
	bool can_remove() const  //能否删除
	{
		return !is_valid;  //无效的子弹才可以被删除
	}

	// 每帧更新子弹状态（自动被游戏主循环调用）
	// 功能：更新动画、移动位置、检测是否飞出地图
	// 参数：delta - 每帧的时间间隔（确保不同设备上移动速度一致）
	virtual void on_update(double delta)
	{
		animation.on_update(delta);  //更新子弹的动画（比如飞行时的帧动画）
		position += velocity * delta;  //更新位置：当前位置 = 速度 × 时间（实现平滑移动）

		// 获取地图的边界范围（从配置管理器中读取，确保子弹不会飞出地图）
		static const SDL_Rect& rect_map
			= ConfigManager::instance()->rect_tile_map;  //检测边界

		// 检查子弹是否飞出地图外（上下左右四个方向）
		// 原理：子弹的碰撞体积边缘超出地图边界就算飞出
		if (position.x - size.x / 2 <= rect_map.x  //左边超出
			|| position.x + size.x / 2 >= rect_map.x + rect_map.w  //右边超出
			|| position.y - size.y / 2 <= rect_map.y  //上边超出
			|| position.y + size.y / 2 >= rect_map.y + rect_map.h) //下边超出
		{
			is_valid = false;  //飞出地图后标记为无效（等待被删除）
		}
	}

	// 渲染子弹（自动被游戏主循环调用，在屏幕上显示子弹）
	// 参数：renderer - SDL的渲染器（用于绘制图像）
	virtual void on_render(SDL_Renderer* renderer)  //渲染
	{
		static SDL_Point point;  //临时存储绘制的起点（左上角坐标）

		// 计算子弹图像的左上角位置：以子弹中心位置为基准，减去一半大小（因为图像锚点在中心）
		point.x = (int)(position.x - size.x / 2);
		point.y = (int)(position.y - size.y / 2);

		// 绘制子弹的当前动画帧，可能带旋转角度（比如弓箭会朝向飞行方向）
		animation.on_render(renderer, point, angle_anim_rotated);
	}

	// 处理子弹与敌人的碰撞逻辑（当子弹击中敌人时调用）
	// 参数：enemy - 被击中的敌人对象
	virtual void on_collide(Enemy* enemy)  //子弹打到了哪个敌人
	{
		// 碰撞后子弹失效，不再继续飞行和碰撞
		is_valid = false;
		is_collisional = false;
	}

protected:
	Vector2 size; // 子弹的碰撞体积大小（宽和高），用于碰撞检测
	Vector2 velocity; // 飞行速度（向量，包含方向和大小）
	Vector2 position; // 当前位置（中心坐标）

	Animation animation; // 子弹的动画（比如飞行时的动画、爆炸动画等）
	bool can_rotated = false;  // 是否允许旋转（比如弓箭需要旋转朝向飞行方向，炮弹可能不需要）

	double damage = 0;  // 子弹的伤害值（击中敌人后敌人会扣这么多血）
	double damage_range = -1;  // 伤害范围（-1表示单体伤害，正数表示范围半径，比如炮弹爆炸范围）

private:
	bool is_valid = true;  // 子弹是否有效（true：正常飞行；false：已击中目标或飞出地图，等待删除）
	bool is_collisional = true;  // 是否可以发生碰撞（true：还能击中敌人；false：已碰撞过，不再检测）
	double angle_anim_rotated = 0;  // 动画旋转角度（用于让子弹朝向飞行方向）

};

#endif // !_BULLET_H_