#pragma once
#ifndef _START_SCREEN_H_
#define _START_SCREEN_H_

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>
#include <cmath>
#include <iostream>

// StartScreen: 启动/开始界面的小组件
// 说明（尽可能详细、面向初学者）：
// - 这个类用于在游戏进入主循环前显示一个开始画面（Splash/Title 屏幕），
//   通常会在主界面按 Enter 后开始真正的游戏逻辑。
// - 使用方法：
//   1) 构造 StartScreen 对象。 2) 调用 init(renderer, font) 初始化（需要一个有效的 SDL_Renderer 和 TTF_Font）。
//   3) 在主循环中：
//        - 轮询 SDL 事件并传入 start.handle_event(event) 处理用户输入。
//        - 调用 start.update(delta) 更新动画参数。
//        - 调用 start.render() 绘制到屏幕。
//        - 使用 start.finished() 查询用户是否按下 Enter 开始游戏；使用 start.quit_requested() 查询是否请求退出。
//   4) 结束后调用 start.destroy() 清理资源（仅清理 StartScreen 自己创建的资源，字体由 ResourcesManager 管理）。
// - 该类内部会把提示文字渲染为纹理（SDL_Texture），并使用一个简单的正弦函数控制文字的透明度脉动效果。

class StartScreen
{
public:
	StartScreen() = default;
	~StartScreen() { destroy(); }

	// init: 初始化 StartScreen
	// 参数：
	// - renderer: 已创建并有效的 SDL_Renderer，用于创建纹理和最终渲染
	// - font: 已加载的 TTF_Font，用于渲染提示文字（不在此释放）
	// 返回值：初始化成功返回 true，失败返回 false
	// 主要操作：渲染提示文字到 SDL_Surface -> 创建 SDL_Texture 保存到 members 中，
	// 并初始化窗口大小与动画参数。
	bool init(SDL_Renderer* renderer, TTF_Font* font)
	{
		if (!renderer || !font) return false;
		this->renderer = renderer;
		this->font = font;

		// 要显示的主文本
		text = u8"按 Enter 开始游戏";
		color = { 255,255,255,255 };

		// 使用 TTF_RenderUTF8_Blended 将文本渲染到 Surface（抗锯齿，带 alpha）
		SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
		if (!surf)
		{
			// 如果渲染失败，输出错误到 cerr 并返回 false
			std::cerr << "StartScreen: TTF_RenderUTF8_Blended failed: " << TTF_GetError() << std::endl;
			return false;
		}

		// 将 Surface 转换为 Texture，以便在渲染循环中复用
		tex = SDL_CreateTextureFromSurface(renderer, surf);
		if (!tex)
		{
			std::cerr << "StartScreen: CreateTexture failed: " << SDL_GetError() << std::endl;
			SDL_FreeSurface(surf);
			return false;
		}

		// 保存文本宽高，后续用于居中绘制
		text_w = surf->w;
		text_h = surf->h;
		SDL_FreeSurface(surf);

		// 获取渲染目标的输出尺寸（窗口/渲染目标尺寸），用于布局居中
		// 如果获取失败，使用常见默认尺寸 1280x720
		if (SDL_GetRendererOutputSize(renderer, &win_w, &win_h) != 0)
			win_w = 1280, win_h = 720;

		// 初始化状态
		is_done = false;     // 是否按下 Enter
		want_quit = false;   // 是否请求退出（如按下 Esc 或关闭窗口）
		time_acc = 0.0;      // 动画时间累积（用于控制透明度脉动）
		current_alpha = 255; // 纹理当前 alpha 值
		return true;
	}

	// handle_event: 处理 SDL_Event
	// - 监听 SDL_QUIT（窗口关闭）事件并设置 want_quit
	// - 监听键盘按下事件：Enter/KP_ENTER 标记 is_done；Escape 标记 want_quit
	void handle_event(const SDL_Event& e)
	{
		if (e.type == SDL_QUIT) want_quit = true;
		else if (e.type == SDL_KEYDOWN)
		{
			if (e.key.keysym.sym == SDLK_RETURN || e.key.keysym.sym == SDLK_KP_ENTER)
				is_done = true; // 按 Enter 开始游戏
			else if (e.key.keysym.sym == SDLK_ESCAPE)
				want_quit = true; // 按 Esc 退出
		}
	}

	// update: 更新动画状态（每帧调用）
	// 参数 dt: 两帧间隔时间（秒）
	// 功能：累积时间并计算当前 alpha，使提示文本有淡入淡出/脉动效果
	void update(double dt)
	{
		time_acc += dt;
		// 使用正弦函数得到 0..1 的周期值 t
		double t = std::sin(time_acc * 2.0) * 0.5 + 0.5; // 0..1
		// 映射到 alpha 区间 160..255，使文字在较亮与较暗之间脉动
		current_alpha = (Uint8)(160 + 95 * t); // 160..255
	}

	// render: 在当前 renderer 上绘制启动界面
	// 主要绘制：
	//  1) 半透明黑色覆盖整个屏幕（让后面的场景变暗）
	//  2) 居中的主提示文字（带 alpha 脉动）
	//  3) 在主文字下方绘制较小的提示（按 Enter 开始 / 英文提示）
	void render()
	{
		// 半透明黑色覆盖背景
		SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 200);
		SDL_Rect full = { 0,0,win_w,win_h };
		SDL_RenderFillRect(renderer, &full);

		// 主提示文字：使用先前创建的 texture
		if (tex)
		{
			SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
			SDL_SetTextureAlphaMod(tex, current_alpha); // 设置当前透明度
			SDL_Rect dst;
			dst.w = text_w;
			dst.h = text_h;
			dst.x = (win_w - dst.w) / 2; // 水平居中
			dst.y = (win_h - dst.h) / 2; // 垂直居中
			SDL_RenderCopy(renderer, tex, nullptr, &dst);
		}

		// 小提示（Enter 两语），这里直接每次动态渲染文本到 Surface 再创建纹理并绘制，随后释放 surface/texture
		// 这种做法简单但代价较高（建议频繁渲染时缓存），不过 StartScreen 只在启动时使用，性能可以接受
		const char* hint = u8"按 Enter 开始 / Press Enter to Start";
		SDL_Color hintCol = { 200,200,200,200 };
		SDL_Surface* s2 = TTF_RenderUTF8_Blended(font, hint, hintCol);
		if (s2)
		{
			SDL_Texture* t2 = SDL_CreateTextureFromSurface(renderer, s2);
			if (t2)
			{
				int w = s2->w, h = s2->h;
				// 将小提示放在主提示文字下方 16 像素位置
				SDL_Rect d2 = { (win_w - w) / 2, (win_h - s2->h) / 2 + text_h + 16, w, h };
				SDL_SetTextureAlphaMod(t2, 200); // 小提示略微透明
				SDL_RenderCopy(renderer, t2, nullptr, &d2);
				SDL_DestroyTexture(t2);
			}
			SDL_FreeSurface(s2);
		}
	}

	// finished: 外部查询是否按下 Enter 准备开始游戏
	bool finished() const { return is_done; }
	// quit_requested: 外部查询是否请求退出（窗口关闭或按 Esc）
	bool quit_requested() const { return want_quit; }

	// destroy: 释放 StartScreen 自己创建的资源（texture），但不释放 font（由 ResourcesManager 管理）
	void destroy()
	{
		if (tex) { SDL_DestroyTexture(tex); tex = nullptr; }
		// 字体由 ResourcesManager 管理，不在此释放
		font = nullptr;
	}

private:
	SDL_Renderer* renderer = nullptr; // 渲染器指针（外部提供）
	TTF_Font* font = nullptr;         // 字体指针（外部提供并由资源管理器管理生命周期）
	SDL_Texture* tex = nullptr;       // 主提示文字的纹理（由 init 创建并在 destroy 中销毁）
	std::string text;                 // 主提示文字内容
	SDL_Color color;                  // 主提示文字颜色
	int text_w = 0, text_h = 0;       // 主提示文字的宽高（像素）
	int win_w = 0, win_h = 0;         // 渲染窗口/目标的宽高（像素），用于居中计算
	bool is_done = false;             // 标记是否按下 Enter
	bool want_quit = false;           // 标记是否请求退出
	double time_acc = 0.0;            // 动画时间累积（用于计算 alpha 脉动）
	Uint8 current_alpha = 255;        // 当前主提示文字的透明度
};

#endif // !_START_SCREEN_H_