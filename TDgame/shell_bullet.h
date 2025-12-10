#pragma once
#ifndef _SHELL_BULLET_H_
#define _SHELL_BULLET_H_

// 引入基础子弹类（炮弹子弹继承自基础子弹，拥有基础子弹的核心功能）
#include "bullet.h"
// 引入资源管理器（用于加载炮弹的图片、爆炸效果和音效资源）
#include "resources_manager.h"

// 炮弹子弹类：继承自基础子弹类Bullet
// 特性：拥有飞行动画，击中目标后会播放爆炸动画和音效，并且有范围伤害效果
class ShellBullet : public Bullet
{
public:
	// 构造函数：初始化炮弹的飞行动画、爆炸动画、碰撞体积和伤害范围等属性
	ShellBullet()
	{
		// 加载炮弹飞行时的纹理资源（图片）
		// static关键字确保纹理只加载一次，避免重复读取文件浪费资源
		static SDL_Texture* tex_shell = ResourcesManager::instance()
			->get_texture_pool().find(ResID::Tex_BulletShell)->second;
		// 加载爆炸效果的纹理资源（图片）
		static SDL_Texture* tex_explode = ResourcesManager::instance()
			->get_texture_pool().find(ResID::Tex_EffectExplode)->second;

		// 定义炮弹飞行动画的帧索引列表：使用0和1两帧（比如炮弹旋转或尾部火焰效果）
		static const std::vector<int> idx_list = { 0, 1 };
		// 定义爆炸动画的帧索引列表：使用0到4共5帧（模拟爆炸从发生到消失的过程）
		static const std::vector<int> idx_explode_list = { 0, 1, 2, 3, 4 };

		// 配置炮弹飞行动画：循环播放（飞行过程中动画一直动）
		animation.set_loop(true);
		// 飞行动画帧间隔：0.1秒切换一帧（控制动画播放速度）
		animation.set_interval(0.1);
		// 设置飞行动画帧数据：纹理为tex_shell，图片是2列1行，使用idx_list中的帧
		animation.set_frame_data(tex_shell, 2, 1, idx_list);

		// 配置爆炸动画：不循环播放（爆炸效果只播放一次）
		animation_explode.set_loop(false);
		// 爆炸动画帧间隔：0.1秒切换一帧（控制爆炸速度）
		animation_explode.set_interval(0.1);
		// 设置爆炸动画帧数据：纹理为tex_explode，图片是5列1行，使用idx_explode_list中的帧
		animation_explode.set_frame_data(tex_explode, 5, 1, idx_explode_list);
		// 设置爆炸动画播放结束后的回调函数：当爆炸动画播完，标记炮弹为无效（会被自动删除）
		animation_explode.set_on_finished(
			[&]()
			{
				make_invalid();
			});

		// 设置炮弹的范围伤害半径：96像素（范围内的敌人都会受到伤害，参考enemy_manager中的碰撞逻辑）
		damage_range = 96;
		// 设置炮弹的碰撞体积大小：48x48像素（和游戏中单个格子大小一致，用于碰撞检测）
		size.x = 48, size.y = 48;
	}

	// 析构函数：使用默认实现
	// 说明：炮弹的纹理等资源由资源管理器统一管理，爆炸动画也无需手动清理，因此不需要额外操作
	~ShellBullet() = default;

	// 重写更新方法：每帧更新炮弹状态（飞行或爆炸）
	// 参数delta：当前帧与上一帧的时间间隔（用于平滑动画和移动）
	void on_update(double delta) override
	{
		// 如果炮弹还能碰撞（处于飞行状态），就调用父类的更新方法（处理飞行移动和基础动画）
		if (can_collide())
		{
			Bullet::on_update(delta);
			return;
		}

		// 如果已经不能碰撞（已击中目标），就更新爆炸动画（播放爆炸效果）
		animation_explode.on_update(delta);
	}

	// 重写渲染方法：根据状态渲染炮弹或爆炸效果
	// 参数renderer：SDL渲染器（用于绘制图像）
	void on_render(SDL_Renderer* renderer) override
	{
		// 如果炮弹还能碰撞（飞行中），调用父类的渲染方法（绘制飞行中的炮弹）
		if (can_collide())
		{
			Bullet::on_render(renderer);
			return;
		}

		// 如果已经不能碰撞（爆炸中），绘制爆炸效果
		static SDL_Point point; // 用于存储爆炸效果的绘制起点

		// 计算爆炸效果的左上角坐标：让爆炸效果以炮弹位置为中心（因为爆炸范围是96x96，所以减去96/2）
		point.x = (int)(position.x - 96 / 2);
		point.y = (int)(position.y - 96 / 2);

		// 渲染爆炸动画（从point位置开始绘制）
		animation_explode.on_render(renderer, point);
	}

	// 重写碰撞处理方法：当炮弹击中敌人时调用
	// 参数enemy：被击中的敌人（此处主要用于触发爆炸，范围伤害在enemy_manager中处理）
	void on_collide(Enemy* enemy) override
	{
		// 获取音效资源池（通过资源管理器单例获取所有游戏音效）
		static const ResourcesManager::SoundPool& sound_pool
			= ResourcesManager::instance()->get_sound_pool();

		// 播放炮弹击中的音效：使用空闲声道（-1），播放一次（0）
		Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_ShellHit)->second, 0);

		// 禁用碰撞：标记炮弹进入爆炸状态（后续会播放爆炸动画，不再参与飞行和碰撞检测）
		disable_collide();
	}

private:
	Animation animation_explode; // 爆炸动画对象（专门用于播放炮弹击中后的爆炸效果）

};


#endif // !_SHELL_BULLET_H_