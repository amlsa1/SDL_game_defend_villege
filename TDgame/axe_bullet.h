#pragma once
#ifndef _AXE_BULLET_H_
#define _AXE_BULLET_H_

// 引入基础子弹类（斧头子弹继承自基础子弹，拥有基础子弹的所有功能）
#include "bullet.h"
// 引入资源管理器（用于加载斧头子弹的图片和音效资源）
#include "resources_manager.h"

// 斧头子弹类：继承自基础子弹类Bullet
// 特性：拥有旋转动画，击中敌人后会播放随机音效并使敌人减速
class AxeBullet : public Bullet
{
public:
	// 构造函数：初始化斧头子弹的动画、碰撞体积等属性
	AxeBullet()
	{
		// 加载斧头子弹的纹理资源（图片）
		// static关键字确保纹理只加载一次，节省内存，避免重复读取文件
		static SDL_Texture* tex_axe = ResourcesManager::instance()
			->get_texture_pool().find(ResID::Tex_BulletAxe)->second;

		// 定义动画帧的索引列表：使用0到8号帧组成斧头旋转的动画（共9帧，实现旋转效果）
		static const std::vector<int> idx_list = { 0, 1, 2, 3, 4, 5, 6, 7, 8 };

		// 设置动画循环播放（斧头飞行时一直旋转）
		animation.set_loop(true);
		// 设置动画帧间隔时间：0.1秒切换一帧（控制旋转速度，值越小旋转越快）
		animation.set_interval(0.1);
		// 配置动画帧数据：
		// 参数说明：纹理资源（tex_axe）、纹理的列数（4列）、行数（2行）、使用的帧索引列表（idx_list）
		// 作用：告诉动画系统如何从纹理中截取对应的帧来播放
		animation.set_frame_data(tex_axe, 4, 2, idx_list);

		// 设置斧头子弹的碰撞体积大小：48x48像素（和游戏中单个格子大小一致，用于碰撞检测）
		size.x = 48, size.y = 48;
	}

	// 析构函数：使用默认实现
	// 说明：斧头子弹的纹理等资源由资源管理器统一管理，不需要在这里手动释放
	~AxeBullet() = default;

	// 重写碰撞处理函数：当斧头子弹击中敌人时调用
	// 功能：播放击中音效、使敌人减速、执行基础子弹的碰撞逻辑
	void on_collide(Enemy* enemy) override
	{
		// 获取音效资源池（存储游戏中所有音效，通过资源管理器单例获取）
		static const ResourcesManager::SoundPool& sound_pool
			= ResourcesManager::instance()->get_sound_pool();

		// 随机播放3种斧头击中音效中的一种（让游戏音效更丰富，避免单调）
		// rand() % 3 会生成0、1、2中的随机数，对应三种不同音效
		switch (rand() % 3)
		{
		case 0:
			// 播放第一种击中音效：Mix_PlayChannel参数说明
			// -1：使用空闲的声道播放；音效资源：Sound_AxeHit_1；0：只播放一次
			Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_AxeHit_1)->second, 0);
			break;
		case 1:
			// 播放第二种击中音效
			Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_AxeHit_2)->second, 0);
			break;
		case 2:
			// 播放第三种击中音效
			Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_AxeHit_3)->second, 0);
			break;
		}

		// 调用敌人的减速方法（斧头子弹的特殊效果：击中后使敌人速度变慢）
		enemy->slow_down();

		// 调用父类（Bullet）的碰撞处理函数
		// 父类中会执行：标记子弹为无效（不再显示和参与碰撞）、禁用碰撞检测等基础逻辑
		Bullet::on_collide(enemy);
	}

};


#endif // !_AXE_BULLET_H_