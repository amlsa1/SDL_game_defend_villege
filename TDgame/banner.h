#pragma once
#ifndef _BANNER_H_
#define _BANNER_H_

#include "timer.h" // 简单的定时器类，用于控制显示时长
#include "vector2.h" // 二维向量/点结构
#include "config_manager.h" // 配置管理，里面有 is_game_win 标志
#include "resources_manager.h" // 资源管理器，获取纹理、音频、字体等

#include <SDL.h>

// Banner：游戏结束时中间弹出的胜利/失败条子
// 说明：
// 这个类负责在屏幕中间显示一条横幅（背景 + 文本图片），比如“你赢了”或“你输了”.
// 它会在构造时设置一个定时器, 显示一段时间后自动标记为结束（用来控制转场或继续下一步）.
class Banner
{
public:
	Banner()
	{
		// 前景和背景图的像素尺寸，硬编码在这里（如果资源改了，这里可能也要改）
		// size_foreground 是放文本的那张图的大小，size_background 是背景条的大小
		size_foreground = { 646, 215 };
		size_background = { 1282, 209 };

		// 设置定时器为单次触发（显示一次后就不再循环）
		timer_display.set_one_shot(true);
		// 显示时间设置为 5 秒（单位同 Timer 的实现），也就是显示 5 秒后自动结束
		timer_display.set_wait_time(5);
		// 定时器超时时执行的回调：把 is_end_display 标记为 true
		// 这里用了一个 lambda 捕获 this（通过 [&]），超时后外部可以通过 check_end_dispaly() 查询到
		timer_display.set_on_timeout(
			[&]()
			{
				is_end_display = true; // 超时后标记为结束
			});
	}

	~Banner() = default; // 这里不做额外清理，纹理由资源管理器统一管理

	// 设置横幅中心点，外部传入屏幕坐标（Vector2）
	void set_center_position(const Vector2& pos)
	{
		pos_center = pos; // 记录传入的位置，后面渲染会用到
	}

	// 更新函数，delta 是帧间时间，用于更新计时器以及每帧可能需要切换的纹理
	void on_update(double delta)
	{
		// 更新内部定时器，这会触发计时逻辑（比如倒计时）
		timer_display.on_update(delta);

		// 每帧从资源池里拿当前需要显示的纹理（胜利或失败文本贴图，和背景条贴图）
		const ResourcesManager::TexturePool& tex_pool
			= ResourcesManager::instance()->get_texture_pool();
		const ConfigManager* instance = ConfigManager::instance();

		// 根据配置里的 is_game_win 决定前景要用哪张图（赢 或 输）
		tex_foreground = tex_pool.find(instance->is_game_win ? ResID::Tex_UIWinText : ResID::Tex_UILossText)->second;
		// 背景条的纹理（固定）
		tex_background = tex_pool.find(ResID::Tex_UIGameOverBar)->second;
	}

	// 渲染函数，把背景和前景按中心位置绘制到屏幕上
	void on_render(SDL_Renderer* renderer)
	{
		static SDL_Rect rect_dst; // 临时矩形，用来传给 SDL_RenderCopy

		// 先算出背景的绘制矩形：以 pos_center 为中心，左上角 = center - size/2
		rect_dst.x = (int)(pos_center.x - size_background.x / 2);
		rect_dst.y = (int)(pos_center.y - size_background.y / 2);
		rect_dst.w = (int)size_background.x, rect_dst.h = (int)size_background.y;
		// 把背景纹理拷贝到渲染目标上
		SDL_RenderCopy(renderer, tex_background, nullptr, &rect_dst);

		// 再计算前景（文本图）的绘制矩形，同样以中心为基准
		rect_dst.x = (int)(pos_center.x - size_foreground.x / 2);
		rect_dst.y = (int)(pos_center.y - size_foreground.y / 2);
		rect_dst.w = (int)size_foreground.x, rect_dst.h = (int)size_foreground.y;
		// 绘制前景（比如“你赢了”的贴图）
		SDL_RenderCopy(renderer, tex_foreground, nullptr, &rect_dst);
	}

	// 这里的函数名有个小笔误：check_end_dispaly -> display 的拼写错误，但不要随意改名，外部可能在用
	// 这个函数的用途很明确：外部轮询它来判断横幅是否到期（定时器走完）
	bool check_end_dispaly()
	{
		return is_end_display; // 返回是否已经结束显示
	}

private:
	Vector2 pos_center; // 横幅中心点（屏幕坐标，以像素为单位）

	Vector2 size_foreground; // 前景图大小（像素）
	Vector2 size_background; // 背景图大小（像素）

	// 从资源管理器中拿到的纹理指针（不负责释放）
	SDL_Texture* tex_foreground = nullptr;
	SDL_Texture* tex_background = nullptr;

	Timer timer_display; // 控制显示时长的定时器
	bool is_end_display = false; // 标记横幅是否显示结束（定时器到了）

};

#endif // !_BANNER_H_
