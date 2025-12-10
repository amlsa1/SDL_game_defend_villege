#ifndef _ARROW_BULLET_H_
#define _ARROW_BULLET_H_

// 引入子弹基类（弓箭子弹基于基础子弹扩展）
#include "bullet.h"
// 引入资源管理器（用于加载弓箭的图片和音效资源）
#include "resources_manager.h"

// 弓箭子弹类：继承自基础子弹类Bullet
// 作用：实现弓箭子弹的特有功能，比如飞行动画、旋转特性、击中音效等
class ArrowBullet : public Bullet  //弓箭类
{
public:
	// 构造函数：初始化弓箭子弹的动画、属性等
	ArrowBullet()
	{
		// 加载弓箭子弹的纹理资源（图片）
		// static关键字确保纹理只加载一次，避免重复加载浪费内存
		static SDL_Texture* tex_arrow = ResourcesManager::instance()
			->get_texture_pool().find(ResID::Tex_BulletArrow)->second;  //获取弓箭的图片资源

		// 定义动画帧的索引列表：这里用0和1两帧组成动画（比如弓箭飞行时的飘动效果）
		static const std::vector<int> idx_list = { 0, 1 };  //动画索引（两帧）

		// 设置动画循环播放（弓箭飞行时动画一直动）
		animation.set_loop(true); //循环播放
		// 设置动画帧间隔时间：0.1秒切换一帧（控制动画播放速度）
		animation.set_interval(0.1);  //时间间隔
		// 配置动画帧数据：
		// 参数分别是：纹理资源、纹理的列数、行数、使用的帧索引列表
		// 这里tex_arrow是2列1行的图片，使用第0和1帧
		animation.set_frame_data(tex_arrow, 2, 1, idx_list);  //根据图片播放动画  

		// 允许弓箭旋转（飞行时朝向移动方向，比如朝左飞就向左偏，朝右飞就向右偏）
		can_rotated = true;  //可以旋转
		// 设置弓箭的碰撞体积大小：48x48像素（和游戏中的单元格大小一致，用于碰撞检测）
		size.x = 48, size.y = 48;  //一个单元格是48x48
	}

	// 析构函数：使用默认实现，不需要额外清理资源（纹理由资源管理器统一管理）
	~ArrowBullet() = default;

	// 重写碰撞处理函数：当弓箭击中敌人时调用
	// 功能：播放击中音效，并执行基类的碰撞逻辑（标记子弹无效等）
	void on_collide(Enemy* enemy) override
	{
		// 获取音效资源池（存储所有游戏音效）
		static const ResourcesManager::SoundPool& sound_pool
			= ResourcesManager::instance()->get_sound_pool(); //音效

		// 随机播放3种弓箭击中音效中的一种（让游戏音效更丰富）
		// rand() % 3 会生成0、1、2中的一个随机数
		switch (rand() % 3)  //随机播放受击音效
		{
		case 0:
			// 播放第一种击中音效：Mix_PlayChannel(-1表示用空闲声道, 音效资源, 0表示只播放一次)
			Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_ArrowHit_1)->second, 0);
			break;
		case 1:
			// 播放第二种击中音效
			Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_ArrowHit_2)->second, 0);
			break;
		case 2:
			// 播放第三种击中音效
			Mix_PlayChannel(-1, sound_pool.find(ResID::Sound_ArrowHit_3)->second, 0);
			break;
		}

		// 调用父类（Bullet）的碰撞处理函数：标记子弹无效、禁用碰撞等
		Bullet::on_collide(enemy);  //父类敌人是否碰撞
	}

};


#endif // !_ARROW_BULLET_H_