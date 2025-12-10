#pragma once
#ifndef _SETTINGS_PANEL_H_
#define _SETTINGS_PANEL_H_

#include <SDL.h> // SDL 基础库，包含窗口、渲染、事件等类型
#include <SDL_ttf.h> // SDL_ttf 字体渲染库，用于绘制文本
#include <SDL_mixer.h> // SDL_mixer 音频库，用于控制音乐/音效音量与播放
#include <SDL2_gfxPrimitives.h> // 扩展图形绘制库，包含圆角矩形、圆等函数
#include <string> // std::string
#include <vector> // std::vector
#include <algorithm> // std::max / std::min

// 设置面板（SettingsPanel）
// 说明：
// - 这是一个独立的 GUI 面板，不继承自 Panel。用于控制音乐开关、音量以及查看游戏教程。
// - 使用时需要先调用 init() 传入 SDL_Window / SDL_Renderer / TTF_Font。
// - 调用 show() 后，会开始接收事件并在 render() 中绘制自身。调用 hide() 隐藏面板。
class SettingsPanel
{
public:
	SettingsPanel() = default; // 默认构造函数（不做额外操作）
	~SettingsPanel() { destroy(); } // 析构时调用 destroy 清理面板状态（这里只是重置内部标志位）

	// 初始化：传入窗口、渲染器和字体指针
	// 参数：win - 应用的 SDL_Window*，ren - 用于渲染的 SDL_Renderer*，f - 用于渲染文本的 TTF_Font*
	// 返回：成功返回 true（所有指针有效），否则 false
	bool init(SDL_Window* win, SDL_Renderer* ren, TTF_Font* f)
	{
		// 检查传入的指针是否有效，如果任一为空则初始化失败
		if (!win || !ren || !f) return false;

		// 保存传入的窗口、渲染器和字体到成员变量，后续绘制和事件处理要使用它们
		window = win;
		renderer = ren;
		font = f;

		// 初始状态：面板不可见
		visible = false;

		// 默认背景音乐开启（默认为 true），这个值控制开关显示与播放/暂停的行为
		bgm_enabled = true; // 初始音乐开启

		// 读取当前音乐系统的音量（Mix_VolumeMusic(-1) 返回当前音乐音量 0..128）
		volume = Mix_VolumeMusic(-1); // 读取当前音乐音量

		// 设置面板宽高与内边距（用于布局），这些值会在 update_geometry 中用于居中计算
		panel_w = 520; // 面板宽度（像素）
		panel_h = 360; // 面板高度（像素）
		margin = 24; // 面板内边距，用于控制控件与边框的距离

		// 滑动条是否正在被拖拽（用于鼠标交互），初始为 false
		dragging_slider = false;

		// 教程页是否显示，初始不显示
		show_tutorial = false;

		// 教程滚动偏移（以行计数），初始为 0
		tutorial_scroll = 0;

		// 示例教程文本（保持原始内容，使用 UTF-8 汉字）
		// 这里使用 std::vector<std::string> 存储每一行文本，render 时逐行绘制
		tutorial_lines = {
			u8"操作说明:",
			u8"移动: W A S D 或 方向键",
			u8"攻击: J (普通), K (技能)",
			u8"建造提示: 选择位置后按放置按钮(默认绑定) ",
			u8"升级与出售: 选中塔后会弹出升级面板(上/左/右选择)",
			u8"拾取道具: 敌人掉落后到达后自动拾取",
			u8"暂停: 按 P 键切换暂停状态",
			u8"目标: 抵御敌人进攻, 保护基地",
			u8"显示: 按 F 切换帧率/调试信息显示"
		};

		return true; // 初始化成功
	}

	// 将面板设置为可见
	void show() { visible = true; }

	// 隐藏面板并关闭教程和滑动状态（避免残留拖拽）
	void hide() { visible = false; show_tutorial = false; dragging_slider = false; }

	// 查询面板当前是否可见
	bool is_visible() const { return visible; }

	// 事件处理：处理键盘、鼠标事件（包含滑动条交互和教程滚动）
	// 参数：e - 从 SDL_PollEvent 或 SDL_WaitEvent 获取的事件
	void handle_event(const SDL_Event& e)
	{
		// 如果面板不可见则不处理任何事件
		if (!visible) return;

		// 在处理事件之前更新几何信息（窗口大小可能改变，面板位置需要重新计算）
		update_geometry();

		// 如果接收到 SDL_QUIT（窗口关闭），设置请求退出标志，后续上层会检查并退出程序
		if (e.type == SDL_QUIT)
		{ request_quit = true; return; }

		// 处理键盘按下事件
		if (e.type == SDL_KEYDOWN)
		{
			// 如果按下 Esc 或 Enter：
			// - 在教程页按下会返回到设置页
			// - 在设置页按下会关闭设置面板
			if (e.key.keysym.sym == SDLK_ESCAPE || e.key.keysym.sym == SDLK_RETURN)
			{
				// 如果当前显示教程页则返回教程（隐藏教程），否则隐藏整个设置面板
				if (show_tutorial) show_tutorial = false;
				else hide();
			}
			// 向上键用于在教程页中向上滚动（减少偏移）
			else if (e.key.keysym.sym == SDLK_UP)
			{
				if (show_tutorial) { tutorial_scroll = std::max(0, tutorial_scroll - 1); }
			}
			// 向下键用于在教程页中向下滚动（增加偏移）
			else if (e.key.keysym.sym == SDLK_DOWN)
			{
				if (show_tutorial) { tutorial_scroll = tutorial_scroll + 1; }
			}
			// 键盘处理完毕后直接返回（不再继续处理鼠标相关逻辑）
			return;
		}

		// 如果当前不是教程页则处理设置主界面的鼠标交互
		if (!show_tutorial)
		{
			// 鼠标左键按下事件处理
			if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
			{
				int mx = e.button.x, my = e.button.y; // 鼠标点击的屏幕坐标

				// BGM 开关区域（与 render 中绘制位置一致）
				// r_bgm.x = panel_x + margin + 120 表示开关在面板内的水平偏移
				SDL_Rect r_bgm = { panel_x + margin + 120, panel_y + margin + 50, 48, 28 };
				// 如果鼠标在开关矩形内，则切换 bgm_enabled 状态并应用（播放/暂停）
				if (point_in_rect(mx, my, r_bgm))
				{
					bgm_enabled = !bgm_enabled; // 切换开关布尔值
					apply_bgm_enabled(); // 根据布尔值执行播放或暂停
					return; // 处理完事件后返回
				}

				// 教程按钮区域（整行按钮，点击后进入教程页）
				SDL_Rect r_tutorial = { panel_x + margin, panel_y + margin + 100, panel_w - 2 * margin, 36 };
				if (point_in_rect(mx, my, r_tutorial))
				{
					show_tutorial = true; // 切换到教程页面
					return;
				}

				// 滑动条区域（用于控制音量）
				SDL_Rect r_slider = get_slider_rect(); // 通过成员函数计算滑动条矩形位置
				if (point_in_rect(mx, my, r_slider))
				{
					dragging_slider = true; // 开启拖拽模式
					update_slider_with_mouse(mx); // 根据当前鼠标 x 位置更新音量
					return;
				}
			}

			// 鼠标移动事件：如果正在拖拽滑动条则随鼠标移动更新音量
			if (e.type == SDL_MOUSEMOTION && dragging_slider)
			{
				update_slider_with_mouse(e.motion.x); // 使用鼠标 x 坐标更新滑块位置和音量
				return;
			}

			// 鼠标左键弹起事件：如果之前处于拖拽滑动条状态，结束拖拽
			if (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_LEFT && dragging_slider)
			{
				dragging_slider = false; // 结束滑块拖拽
				return;
			}
		}
		else
		{
			// 当前显示教程页时的事件处理
			if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
			{
				int mx = e.button.x, my = e.button.y; // 鼠标点击位置
				// 返回按钮矩形（位于面板底部左侧）
				SDL_Rect r_back = { panel_x + margin, panel_y + panel_h - margin - 44, 96, 34 };
				// 如果点击返回按钮则关闭教程页
				if (point_in_rect(mx, my, r_back)) { show_tutorial = false; return; }
			}

			// 鼠标滚轮事件用于上下翻页（每次偏移 3 行）
			if (e.type == SDL_MOUSEWHEEL)
			{
				if (e.wheel.y > 0) tutorial_scroll = std::max(0, tutorial_scroll - 3);
				else tutorial_scroll = tutorial_scroll + 3;
			}
		}
	}

	// 渲染整个设置面板
	void render()
	{
		// 如果面板不可见则不进行任何绘制
		if (!visible) return;

		// 每帧渲染之前更新几何信息（以防窗口大小改变）
		update_geometry();

		// 绘制半透明遮罩层以淡化游戏主界面（使面板更突出）
		SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND); // 开启混合模式以支持透明度
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160); // 半透明黑色
		SDL_Rect full = { 0,0,win_w,win_h }; // 覆盖整个窗口的矩形
		SDL_RenderFillRect(renderer, &full); // 绘制遮罩

		// 绘制面板背景（圆角矩形）
		roundedBoxRGBA(renderer, panel_x, panel_y, panel_x + panel_w, panel_y + panel_h, 10, 28, 28, 34, 240);

		// 绘制标题栏（顶部条）并写标题文字
		roundedBoxRGBA(renderer, panel_x, panel_y, panel_x + panel_w, panel_y + 64, 8, 60, 58, 76, 255);
		render_text_large(u8"设置", panel_x + margin, panel_y + 12, { 245,245,245,255 });
	

		if (!show_tutorial)
		{
			// 教程按钮（整行），用户点击进入教程页
			SDL_Rect r_tutorial = { panel_x + margin, panel_y + margin + 100, panel_w - 2 * margin, 36 };
			roundedBoxRGBA(renderer, r_tutorial.x, r_tutorial.y, r_tutorial.x + r_tutorial.w, r_tutorial.y + r_tutorial.h, 6, 70, 70, 80, 255);
			render_text(u8"查看教程", r_tutorial.x + 18, r_tutorial.y + 8, { 250,250,250,255 });

			// BGM 行（显示当前开关状态）文字说明
			render_text(u8"背景音乐", panel_x + margin, panel_y + margin + 50, { 230,230,230,255 });
			// 绘制开关（开/关视觉）
			draw_toggle(panel_x + margin+120, panel_y + margin + 50, bgm_enabled);

			// 音量滑动条（下移以避免和上面的控件重叠）
			render_text(u8"音量", panel_x + margin, panel_y + margin + 150, { 220,220,220,255 });
			SDL_Rect r_slider = get_slider_rect(); // 计算滑动条矩形
			// 绘制滑动条背景（圆角矩形）
			roundedBoxRGBA(renderer, r_slider.x, r_slider.y, r_slider.x + r_slider.w, r_slider.y + r_slider.h, 6, 48, 48, 58, 255);
			// 计算已填充部分宽度（根据当前音量/最大 128 映射到滑条宽度）
			int fill_w = (int)((double)volume / 128.0 * r_slider.w);
			// 绘制已填充部分（彩色条）
			boxRGBA(renderer, r_slider.x, r_slider.y, r_slider.x + fill_w, r_slider.y + r_slider.h, 140, 110, 170, 255);
			// 绘制滑块圆形把手（位于已填充部分末端）
			filledCircleRGBA(renderer, r_slider.x + fill_w, r_slider.y + r_slider.h/2, 10, 255,255,255,240);
			// 在滑动条右侧显示当前音量百分比文本（将 0..128 转换为 0..100%）
			render_text_small(std::to_string((int)((double)volume/128.0*100)) + std::string(" %"), r_slider.x + r_slider.w + 12, r_slider.y + 2, {200,200,200,255});

			// 页脚提示文本，提示用户如何关闭设置面板
			render_text_small(u8"按 Enter/Esc 关闭设置", panel_x + margin, panel_y + panel_h - margin - 12, { 170,170,180,200 });
		}
		else
		{
			// 教程页面内容渲染（显示多行文本并支持滚动）
			render_text(u8"教程", panel_x + margin, panel_y + 12, { 245,245,245,255 });

			// 文本起始位置与行高设置
			int text_x = panel_x + margin; // 文本绘制左边起点
			int text_y = panel_y + margin + 48; // 第一行文本的纵坐标
			int line_h = 22; // 每行文本占据的垂直高度
			int max_visible = (panel_h - 2*margin - 100) / line_h; // 当前面板内可见的最大行数
			// 逐行绘制教程文本：考虑 tutorial_scroll 偏移
			for (int i = 0; i < (int)tutorial_lines.size(); ++i)
			{
				int idx = i + tutorial_scroll; // 计算实际要绘制的行索引
				if (idx < 0 || idx >= (int)tutorial_lines.size()) break; // 索引超界则跳出
				render_text(tutorial_lines[idx], text_x, text_y + (i * line_h), { 220,220,220,255 }); // 绘制文本
				if (i >= max_visible) break; // 超过可见行则停止绘制，避免越界绘制
			}

			// 返回按钮（在教程页面底部）
			SDL_Rect r_back = { panel_x + margin, panel_y + panel_h - margin - 44, 96, 34 };
			roundedBoxRGBA(renderer, r_back.x, r_back.y, r_back.x + r_back.w, r_back.y + r_back.h, 6, 70,70,80,255);
			render_text(u8"返回", r_back.x + 20, r_back.y + 8, {250,250,250,255});
		}
	}

	// 外部用于检查是否请求退出（例如用户点击窗口关闭）
	bool quit_requested() const { return request_quit; }

	// 隐藏并重置面板中的某些标志（不会释放外部资源）
	void destroy()
	{
		visible = false;
		request_quit = false;
		dragging_slider = false;
		show_tutorial = false;
	}

private:
	// 存储传入的窗口、渲染器和字体指针（由 init 设置）
	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	TTF_Font* font = nullptr;

	// 面板状态变量
	bool visible = false; // 面板当前是否显示
	bool request_quit = false; // 是否请求程序退出（收到 SDL_QUIT）

	// 音频相关
	bool bgm_enabled = true; // 背景音乐开关（true 表示播放）
	int volume = 128; // 音量 0..128（SDL_mixer 使用 0..128 范围）
	bool dragging_slider = false; // 滑动条是否被鼠标拖拽中

	// 布局相关（窗口大小和面板位置/大小）
	int win_w = 1280, win_h = 720; // 窗口宽高默认值
	int panel_w = 520, panel_h = 360; // 面板宽高
	int panel_x = 0, panel_y = 0; // 面板左上角坐标（会在 update_geometry 中计算）
	int margin = 24; // 内边距

	// 教程文本相关
	bool show_tutorial = false; // 是否在显示教程页
	std::vector<std::string> tutorial_lines; // 教程每一行的字符串列表
	int tutorial_scroll = 0; // 教程滚动偏移（以行计数）

	// 根据当前窗口大小计算面板的位置与其它控件的坐标
	void update_geometry()
	{
		SDL_GetWindowSize(window, &win_w, &win_h); // 获取当前窗口大小，存到 win_w/win_h
		panel_x = (win_w - panel_w) / 2; // 使面板在水平方向居中
		panel_y = (win_h - panel_h) / 2; // 使面板在垂直方向居中
	}

	// 简单的点是否在矩形内检测函数
	bool point_in_rect(int x, int y, const SDL_Rect& r) const
	{
		// 返回 true 当且仅当 点 (x,y) 在 矩形 r 的包含范围内（包括边界）
		return (x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h);
	}

	// 计算滑动条的矩形位置（与面板位置相关）
	SDL_Rect get_slider_rect() const
	{
		SDL_Rect r;
		r.x = panel_x + margin; // 滑条左边缘在面板左内边距处
		r.y = panel_y + margin + 170; // 为了不与其它控件冲突，滑条下移 170 像素
		r.w = panel_w - 2 * margin - 80; // 滑条宽度：面板宽度减去左右内边距和额外空间
		r.h = 28; // 滑条高度固定为 28 像素
		return r;
	}

	// 根据鼠标 x 坐标更新滑动条位置并计算音量值
	void update_slider_with_mouse(int mx)
	{
		SDL_Rect r = get_slider_rect(); // 得到滑条矩形
		int relx = mx - r.x; // 计算鼠标相对于滑条左侧的 x 偏移
		relx = std::max(0, std::min(relx, r.w)); // 限制 relx 在 [0, r.w] 范围内
		// 将相对位置映射到 0..128 的音量区间
		volume = (int)((double)relx / r.w * 128.0);
		apply_volume(); // 将新的音量应用到音频系统
	}

	// 绘制一个开关（toggle）控件：如果 on 为真则显示开启样式，否则显示关闭样式
	void draw_toggle(int x, int y, bool on)
	{
		int w = 48, h = 28; // 开关的宽高
		// 绘制开关背景（圆角矩形）
		roundedBoxRGBA(renderer, x, y, x + w, y + h, h/2, 60, 60, 70, 255);
		if (on)
		{
			// 开启状态：绘制右侧为高亮区域，并把手在右侧
			boxRGBA(renderer, x + w/2, y+4, x + w - 4, y + h - 4, 120,180,120,255);
			filledCircleRGBA(renderer, x + w - 12, y + h/2, 8, 255,255,255,255);
		}
		else
		{
			// 关闭状态：绘制左侧为暗色区域，并把手在左侧
			boxRGBA(renderer, x + 4, y+4, x + w/2, y + h - 4, 160,120,140,255);
			filledCircleRGBA(renderer, x + 12, y + h/2, 8, 255,255,255,200);
		}
	}

	// 渲染文本的通用函数：将 UTF-8 字符串渲染到 renderer 的指定坐标
	// 注意：每次渲染会创建一个临时 Surface 和 Texture，使用完要释放
	void render_text(const std::string& txt, int x, int y, SDL_Color col)
	{
		if (!font) return; // 如果未初始化字体则无法渲染文本，直接返回
		SDL_Surface* s = TTF_RenderUTF8_Blended(font, txt.c_str(), col); // 使用 TTF 渲染 UTF8 文本到 Surface
		if (!s) return; // 渲染失败则返回
		SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, s); // 从 Surface 创建 Texture
		if (!t) { SDL_FreeSurface(s); return; } // 创建失败则释放 Surface 并返回
		SDL_Rect dst = { x, y, s->w, s->h }; // 目标矩形：放置在 (x,y) 且大小为 Surface 的尺寸
		SDL_RenderCopy(renderer, t, nullptr, &dst); // 把文字纹理绘制到渲染目标
		SDL_DestroyTexture(t); // 清理创建的纹理
		SDL_FreeSurface(s); // 清理 Surface
	}

	// 小号文本渲染：目前直接调用 render_text（可扩展为使用不同字体/缩放）
	void render_text_small(const std::string& txt, int x, int y, SDL_Color col)
	{
		render_text(txt, x, y, col);
	}

	// 大号文本渲染：目前通过相同函数模拟（可以改为缩放或使用大字号字体）
	void render_text_large(const std::string& txt, int x, int y, SDL_Color col)
	{
		// emulate larger text by scaling current font render
		render_text(txt, x, y, col);
	}

	// 根据 bgm_enabled 布尔值来播放或暂停音乐（控制音乐系统状态）
	void apply_bgm_enabled()
	{
		if (bgm_enabled) Mix_ResumeMusic(); else Mix_PauseMusic();
	}

	// 应用当前音量到音频系统：设置音效与音乐的音量
	void apply_volume()
	{
		Mix_Volume(-1, volume); // 所有通道音效音量
		Mix_VolumeMusic(volume); // 音乐音量
	}

};

#endif // !_SETTINGS_PANEL_H_