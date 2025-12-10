#ifndef _GAME_MANAGER_H_
#define _GAME_MANAGER_H_

#include "banner.h"
#include "manager.h"
#include "config_manager.h"
#include "enemy_manager.h"
#include "wave_manager.h"
#include "resources_manager.h"
#include "tower_manager.h"
#include "bullet_manager.h"
#include "status_bar.h"
#include "panel.h"
#include "place_panel.h"
#include "upgrade_panel.h"
#include "player_manager.h"
#include "start_screen.h"
#include "settings_panel.h" // 新增

#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL2_gfxPrimitives.h>

// GameManager：整个游戏的主控制器单例
// 口语化详细说明：
// - 这个类是游戏的主循环和主要资源/子系统的协调者。
// - 它负责初始化 SDL 子系统、加载配置与资源、创建窗口与渲染器、
//   并驱动游戏的输入/更新/渲染流程。
// - 还负责短暂的启动界面、背景音乐、暂停与设置面板的集成。
// - 注意：GameManager 继承自 Manager<GameManager> 实现单例。
class GameManager : public Manager<GameManager>
{
	friend class Manager<GameManager>;

public:
	// run：程序入口（在 main 中被调用）
	// 参数传入 argc/argv，函数内完成启动画面、主循环的运行与退出
	int run(int argc, char** argv)
	{
		// 先显示启动界面（StartScreen），这段逻辑独立成块以便用户在进入主循环前看到 logo/提示
		{
			StartScreen start;
			TTF_Font* mainFont = nullptr;
			auto& font_pool = ResourcesManager::instance()->get_font_pool();
			auto it = font_pool.find(ResID::Font_Main);
			if (it != font_pool.end())
				mainFont = it->second;

			// 如果字体和 start 初始化成功就显示启动画面直到用户跳过或完成
			if (mainFont && start.init(renderer, mainFont))
			{
				Uint64 last_counter = SDL_GetPerformanceCounter();
				const Uint64 counter_freq = SDL_GetPerformanceFrequency();

				while (!is_quit && !start.finished())
				{
					// 事件循环：把事件传给 StartScreen 处理（例如跳过/点击）
					while (SDL_PollEvent(&event))
					{
						start.handle_event(event);
						if (start.quit_requested()) { is_quit = true; break; }
						if (event.type == SDL_QUIT) { is_quit = true; break; }
					}
					if (is_quit) break;

					// 计时：用高精度计数器计算帧间时间 delta
					Uint64 current_counter = SDL_GetPerformanceCounter();
					double delta = (double)(current_counter - last_counter) / counter_freq;
					last_counter = current_counter;
					start.update(delta); // 更新启动画面动画或进度

					// 清屏并渲染启动画面
					SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
					SDL_RenderClear(renderer);

					start.render();

					SDL_RenderPresent(renderer);

					// 固定帧率：如果这帧渲染太快，则延时到 60 FPS
					if (delta * 1000 < 1000.0 / 60)
						SDL_Delay((Uint32)(1000.0 / 60 - delta * 1000));
				}

				start.destroy(); // 启動畫面资源清理/状态重置
			}
		}

		// 启动界面结束后播放 BGM（循环播放，淡入）并进入主循环
		Mix_FadeInMusic(ResourcesManager::instance()->get_music_pool().find(ResID::Music_BGM)->second, -1, 1500);

		Uint64 last_counter = SDL_GetPerformanceCounter();
		const Uint64 counter_freq = SDL_GetPerformanceFrequency();

		while (!is_quit)
		{
			// 把所有事件入队并处理（on_input 会消费或转发事件）
			while (SDL_PollEvent(&event))
				on_input();

			// 计算 delta 并限制最大帧率到 60 FPS（防止 CPU 飙高）
			Uint64 current_counter = SDL_GetPerformanceCounter();
			double delta = (double)(current_counter - last_counter) / counter_freq;
			last_counter = current_counter;
			if (delta * 1000 < 1000.0 / 60)
				SDL_Delay((Uint32)(1000.0 / 60 - delta * 1000));

			// 更新游戏世界状态
			on_update(delta);

			// 渲染流程：清屏 -> 渲染世界 -> 渲染 UI -> 呈现
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			SDL_RenderClear(renderer);

			on_render();

			// 绘制右上角按钮（在全局渲染完成前画，这样确保按钮在最上层）
			draw_top_right_buttons();

			SDL_RenderPresent(renderer);
		}

		return 0; // 正常退出
	}

protected:
	// 构造函数负责初始化所有底层库、加载地图和配置、创建窗口与渲染器、加载资源以及创建 UI 对象
	// 说明：这里的 init_assert 用于断言步骤成功，否则弹窗并退出。
	GameManager()
	{
		init_assert(!SDL_Init(SDL_INIT_EVERYTHING), u8"Fail SDL！");
		init_assert(IMG_Init(IMG_INIT_JPG | IMG_INIT_PNG), u8"Fail SDL_IMG！");
		init_assert(Mix_Init(MIX_INIT_MP3), u8"Fail SDL_mixer！");
		init_assert(!TTF_Init(), u8"Fail SDL_ttf!");

		// 打开音频设备（采样率 44100、默认格式、2 个声道、缓冲区 2048）
		Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048);

		// 对于需要输入法的系统，启用 IME UI
		SDL_SetHint(SDL_HINT_IME_SHOW_UI, "1");

		ConfigManager* config = ConfigManager::instance(); // 配置单例

		// 依次加载地图、关卡、游戏配置文件，这些是游戏运行的基础数据
		init_assert(config->map.load("map.csv"), u8"fail map!");
		init_assert(config->load_level_config("level.json"), u8"fail level config!");
		init_assert(config->load_game_config("config.json"), u8"fail config!");

		// 创建窗口与渲染器，窗口大小来自配置
		window = SDL_CreateWindow(config->basic_template.window_title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
			config->basic_template.window_width, config->basic_template.window_height, SDL_WINDOW_SHOWN);
		init_assert(window, u8"fail create window!");

		renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE);
		init_assert(renderer, u8"fail create renderer!");

		// 资源管理器负责加载所有贴图/音频/字体，加载完成后才能开始游戏
		init_assert(ResourcesManager::instance()->load_from_file(renderer), u8"fail create renderer!");

		// 生成瓦片地图的纹理缓存（一次性渲染到纹理），用于后续每帧快速绘制地图
		init_assert(generate_tile_map_texture(), u8"fail get_map!");

		// 布局状态：状态栏位置
		status_bar.set_position(15, 15);

		// 创建一些 UI 对象（横幅、放置面板、升级面板）
		banner = new Banner();
		place_panel = new PlacePanel();
		upgrade_panel = new UpgradePanel();

		// 新增：设置面板与暂停状态
		is_paused = false;
		settings_panel = new SettingsPanel();
		// 从 ResourcesManager 取字体初始化设置面板（如果有字体则传入）
		{
			TTF_Font* mainFont = nullptr;
			auto& font_pool = ResourcesManager::instance()->get_font_pool();
			auto it = font_pool.find(ResID::Font_Main);
			if (it != font_pool.end()) mainFont = it->second;
			settings_panel->init(window, renderer, mainFont);
		}
	}

	~GameManager()
	{
		// 析构顺序：先删除自创建的面板等，再销毁 SDL 对象并退出库
		delete settings_panel;
		SDL_DestroyRenderer(renderer);
		SDL_DestroyWindow(window);

		TTF_Quit();
		Mix_Quit();
		IMG_Quit();
		SDL_Quit();
	}

private:
	SDL_Event event; // 当前事件
	bool is_quit = false; // 程序退出标志

	StatusBar status_bar; // 状态栏对象（栈上）

	SDL_Window* window = nullptr; // 主窗口
	SDL_Renderer* renderer = nullptr; // 渲染器

	SDL_Texture* tex_tile_map = nullptr; // 预渲染的地图纹理

	Panel* place_panel = nullptr; // 放置塔面板（多态持有）
	Panel* upgrade_panel = nullptr; // 升级面板
	Banner* banner = nullptr; // 游戏结束横幅

	// 新增：设置面板指针与暂停标志
	SettingsPanel* settings_panel = nullptr;
	bool is_paused = false;

	// 仅展示修改并替换到你的 GameManager 类中关键片段（其余保持不变）
	double last_frame_delta = 1.0 / 60.0; // 用于平滑 FPS 的历史值（可选用途）
	double fps_smooth = 60.0; // 平滑 FPS（未详细使用）

private:
	// 简单的断言辅助函数：如果 flag 为 false 则弹窗并退出
	void init_assert(bool flag, const char* err_msg)
	{
		if (flag) return;

		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, u8"fail !", err_msg, window);
		exit(-1);
	}

	// on_input：处理输入事件的主函数
	// 这里做了很多事情：
	// - 优先把事件交给设置面板（如果它可见）
	// - 处理快捷键 P（切换暂停）
	// - 在暂停状态下只允许打开设置，不响应地图点击等
	// - 优先拦截右上角的暂停/设置按钮点击，消费事件以避免误触发放塔逻辑
	// - 其余情况则处理地图点击以打开放塔或升级面板，并把事件转发给面板和玩家输入
	void on_input()
	{
		static SDL_Point pos_center;
		static SDL_Point idx_tile_selected;
		static ConfigManager* instance = ConfigManager::instance();

		// 如果设置面板正在显示，把事件直接交给它处理，并检查是否请求退出
		if (settings_panel && settings_panel->is_visible())
		{
			settings_panel->handle_event(event);
			if (settings_panel->quit_requested()) is_quit = true;
			return; // 设置面板消费事件，不再进行其它处理
		}

		// 键盘快捷键：P 用于切换暂停状态（按下立即处理）
		if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_p)
		{
			is_paused = !is_paused;
			return;
		}

		// 如果处于暂停状态，消费大多数输入，只允许点击右上角的设置按钮以打开设置面板
		if (is_paused)
		{
			if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT)
			{
				int mx = event.button.x, my = event.button.y;
				int w, h;
				SDL_GetWindowSize(window, &w, &h);
				const int btn_w = 80, btn_h = 34, gap = 8;
				int x_settings = w - btn_w - 12;
				int y = 12;
				// 如果点击到设置按钮区域则打开设置面板
				if (mx >= x_settings && mx <= x_settings + btn_w && my >= y && my <= y + btn_h)
				{
					if (settings_panel) settings_panel->show();
				}
			}
			// 暂停期间不继续处理地图点击、放塔等
			return;
		}

		// 优先处理右上角的暂停和设置按钮点击：如果点击到按钮则消费事件（不继续处理放塔）
		if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT)
		{
			int mx = event.button.x, my = event.button.y;
			int w, h;
			SDL_GetWindowSize(window, &w, &h);
			const int btn_w = 80, btn_h = 34, gap = 8;
			int x_settings = w - btn_w - 12;
			int y = 12;
			int x_pause = x_settings - btn_w - gap;

			// 点击暂停按钮区域
			if (mx >= x_pause && mx <= x_pause + btn_w && my >= y && my <= y + btn_h)
			{
				is_paused = !is_paused;
				return; // 消费事件
			}
			// 点击设置按钮区域
			if (mx >= x_settings && mx <= x_settings + btn_w && my >= y && my <= y + btn_h)
			{
				if (settings_panel) settings_panel->show();
				return; // 消费事件，后续不会触发放塔
			}
		}

		// 如果到这里说明右上角按钮没消费事件，继续处理地图点击逻辑（比如放塔或升级）
		switch (event.type)
		{
		case SDL_QUIT:
			is_quit = true;
			break;
		case SDL_MOUSEBUTTONDOWN:
			if (instance->is_game_over)
				break; // 游戏结束后忽略地图点击
			if (get_cursor_idx_tile(idx_tile_selected, event.motion.x, event.motion.y))
			{
				get_selected_tile_center_pos(pos_center, idx_tile_selected);

				if (check_home(idx_tile_selected))
				{
					upgrade_panel->set_idx_tile(idx_tile_selected);
					upgrade_panel->set_center_pos(pos_center);
					upgrade_panel->show();
				}
				else if (can_place_tower(idx_tile_selected))
				{
					place_panel->set_idx_tile(idx_tile_selected);
					place_panel->set_center_pos(pos_center);
					place_panel->show();
				}
			}
			break;
		default:
			break;
		}

		// 把事件传给面板和玩家管理器做进一步处理（例如面板内部的鼠标移动/点击、玩家输入）
		if (!instance->is_game_over)
		{
			place_panel->on_input(event);
			upgrade_panel->on_input(event);
			PlayerManager::instance()->on_input(event);
		}
	}

	// on_update：每帧的游戏状态更新
	// - 如果设置面板可见或游戏处于暂停，则跳过游戏实体更新（玩家/塔/敌人等停止）
	// - 否则按顺序更新 UI（状态栏）、面板、波次、敌人、金币、子弹、塔和玩家等子系统
	void on_update(double delta)
	{
		static bool is_game_over_last_tick = false;
		static ConfigManager* instance = ConfigManager::instance();

		// 如果设置面板打开或处于暂停则跳过游戏实体更新（但可以继续渲染 UI）
		if (settings_panel && settings_panel->is_visible()) return;
		if (is_paused) return;

		if (!instance->is_game_over)
		{
			// 常规游戏更新顺序：先 UI 的文本更新（状态栏），再面板更新，接着游戏逻辑子系统
			status_bar.on_update(renderer);
			place_panel->on_update(renderer);
			upgrade_panel->on_update(renderer);
			WaveManager::instance()->on_update(delta);
			EnemyManager::instance()->on_update(delta);
			CoinManager::instance()->on_update(delta);
			BulletManager::instance()->on_update(delta);
			TowerManager::instance()->on_update(delta);
			PlayerManager::instance()->on_update(delta);

			return; // 正常游戏更新结束
		}

		// 下面处理游戏结束时的逻辑：音乐淡出并播放胜/败音效，只在第一次进入游戏结束状态时触发
		if (!is_game_over_last_tick && instance->is_game_over)
		{
			static const ResourcesManager::SoundPool& sound_pool
				= ResourcesManager::instance()->get_sound_pool();

			Mix_FadeOutMusic(1500);
			Mix_PlayChannel(-1, sound_pool.find(instance->is_game_win ? ResID::Sound_Win : ResID::Sound_Loss)->second, 0);
		}

		is_game_over_last_tick = instance->is_game_over;

		// 更新横幅（横幅会在一定时间后把 is_end_display 置为 true）
		banner->on_update(delta);
		if (banner->check_end_dispaly())
			is_quit = true; // 横幅显示完毕后退出游戏
	}

	// on_render：负责把整个世界和 UI 绘制到渲染器上
	void on_render()
	{
		static ConfigManager* instance = ConfigManager::instance();
		static SDL_Rect& rect_dst = instance->rect_tile_map;
		SDL_RenderCopy(renderer, tex_tile_map, nullptr, &rect_dst); // 绘制预渲染的地图纹理

		// 按层次绘制游戏对象：敌人 -> 掉落 -> 子弹 -> 塔 -> 玩家
		EnemyManager::instance()->on_render(renderer);
		CoinManager::instance()->on_render(renderer);
		BulletManager::instance()->on_render(renderer);
		TowerManager::instance()->on_render(renderer);
		PlayerManager::instance()->on_render(renderer);

		// 在非游戏结束状态下绘制交互面板与状态栏
		if (!instance->is_game_over)
		{
			place_panel->on_render(renderer);
			upgrade_panel->on_render(renderer);
			status_bar.on_render(renderer);

			// 若暂停，绘制半透明遮罩与提示文字（交互被暂停，但 UI 仍然显示）
			if (is_paused)
			{
				int w, h;
				SDL_GetWindowSize(window, &w, &h);
				SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
				SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160);
				SDL_Rect full = { 0,0,w,h };
				SDL_RenderFillRect(renderer, &full);

				// 绘制暂停文字和打开设置面板的提示（使用主字体渲染）
				TTF_Font* mainFont = nullptr;
				auto& font_pool = ResourcesManager::instance()->get_font_pool();
				auto it = font_pool.find(ResID::Font_Main);
				if (it != font_pool.end()) mainFont = it->second;
				if (mainFont)
				{
					SDL_Color c = { 255,255,255,255 };
					SDL_Surface* s = TTF_RenderUTF8_Blended(mainFont, u8"已暂停 (P 恢复)", c);
					if (s)
					{
						SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, s);
						SDL_Rect dst = { (w - s->w) / 2, (h - s->h) / 2 - 40, s->w, s->h };
						SDL_RenderCopy(renderer, t, nullptr, &dst);
						SDL_DestroyTexture(t);
						SDL_FreeSurface(s);
					}
					// 教程按钮提示
					SDL_Surface* s2 = TTF_RenderUTF8_Blended(mainFont, u8"按 设置 打开教程", c);
					if (s2)
					{
						SDL_Texture* t2 = SDL_CreateTextureFromSurface(renderer, s2);
						SDL_Rect d2 = { (w - s2->w) / 2, (h - s2->h) / 2 + 4, s2->w, s2->h };
						SDL_RenderCopy(renderer, t2, nullptr, &d2);
						SDL_DestroyTexture(t2);
						SDL_FreeSurface(s2);
					}
				}
			}

			// 如果设置面板可见，把它绘制在最上层（覆盖游戏画面）
			if (settings_panel && settings_panel->is_visible())
			{
				settings_panel->render();
			}

			return; // 非游戏结束的渲染到此为止
		}

		// 游戏结束状态下：绘制横幅（居中）并在横幅计时结束后退出
		int width_screen, height_screen;
		SDL_GetWindowSizeInPixels(window, &width_screen, &height_screen);
		banner->set_center_position({ (double)width_screen / 2, (double)height_screen / 2 });
		banner->on_render(renderer);
	}

	// 绘制右上角按钮（仅负责绘制，点击事件在 on_input 中处理）
	void draw_top_right_buttons()
	{
		int w, h;
		SDL_GetWindowSize(window, &w, &h);
		const int btn_w = 80, btn_h = 34, gap = 8;
		int x_settings = w - btn_w - 12;
		int y = 12;
		int x_pause = x_settings - btn_w - gap;

		// 绘制按钮背景（圆角矩形）
		roundedBoxRGBA(renderer, x_pause, y, x_pause + btn_w, y + btn_h, 6, 40, 40, 48, 220);
		roundedBoxRGBA(renderer, x_settings, y, x_settings + btn_w, y + btn_h, 6, 40, 40, 48, 220);

		// 绘制按钮上的文字（使用主字体）
		TTF_Font* mainFont = nullptr;
		auto& font_pool = ResourcesManager::instance()->get_font_pool();
		auto it = font_pool.find(ResID::Font_Main);
		if (it != font_pool.end()) mainFont = it->second;

		SDL_Color col = { 230,230,230,255 };
		if (mainFont)
		{
			// 暂停按钮文字
			SDL_Surface* s1 = TTF_RenderUTF8_Blended(mainFont, u8"暂停 (P)", col);
			if (s1)
			{
				SDL_Texture* t1 = SDL_CreateTextureFromSurface(renderer, s1);
				SDL_Rect d1 = { x_pause + (btn_w - s1->w) / 2, y + (btn_h - s1->h) / 2, s1->w, s1->h };
				SDL_RenderCopy(renderer, t1, nullptr, &d1);
				SDL_DestroyTexture(t1);
				SDL_FreeSurface(s1);
			}

			// 设置按钮文字
			SDL_Surface* s2 = TTF_RenderUTF8_Blended(mainFont, u8"设置", col);
			if (s2)
			{
				SDL_Texture* t2 = SDL_CreateTextureFromSurface(renderer, s2);
				SDL_Rect d2 = { x_settings + (btn_w - s2->w) / 2, y + (btn_h - s2->h) / 2, s2->w, s2->h };
				SDL_RenderCopy(renderer, t2, nullptr, &d2);
				SDL_DestroyTexture(t2);
				SDL_FreeSurface(s2);
			}
		}
	}

	// generate_tile_map_texture: 使用当前窗口尺寸计算居中，并在创建前销毁旧的 tex_tile_map
	bool generate_tile_map_texture()
	{
		const Map& map = ConfigManager::instance()->map;
		const TileMap& tile_map = map.get_tile_map();
		SDL_Rect& rect_tile_map = ConfigManager::instance()->rect_tile_map;
		SDL_Texture* tex_tile_set = ResourcesManager::instance()->get_texture_pool().find(ResID::Tex_Tileset)->second;

		int width_tex_tile_set, height_tex_tile_set;
		SDL_QueryTexture(tex_tile_set, nullptr, nullptr, &width_tex_tile_set, &height_tex_tile_set);
		int num_tile_single_line = (int)std::ceil((double)width_tex_tile_set / SIZE_TILE);

		int width_tex_tile_map = (int)map.get_width() * SIZE_TILE;
		int height_tex_tile_map = (int)map.get_height() * SIZE_TILE;

		// 销毁旧纹理（如果存在）
		if (tex_tile_map)
		{
			SDL_DestroyTexture(tex_tile_map);
			tex_tile_map = nullptr;
		}

		// 创建一个目标纹理，把整张地图渲染到这个纹理上，便于每帧直接绘制整张地图
		tex_tile_map = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
			SDL_TEXTUREACCESS_TARGET, width_tex_tile_map, height_tex_tile_map);
		if (!tex_tile_map) return false;

		// 使用窗口尺寸居中放置地图纹理
		int win_w = 0, win_h = 0;
		SDL_GetWindowSize(window, &win_w, &win_h);

		rect_tile_map.x = (win_w - width_tex_tile_map) / 2;
		rect_tile_map.y = (win_h - height_tex_tile_map) / 2;
		rect_tile_map.w = width_tex_tile_map;
		rect_tile_map.h = height_tex_tile_map;

		SDL_SetTextureBlendMode(tex_tile_map, SDL_BLENDMODE_BLEND);
		SDL_SetRenderTarget(renderer, tex_tile_map);

		// 把每个瓦片从 tileset 拷贝到地图纹理上（包括地形和装饰）
		for (int y = 0; y < map.get_height(); y++)
		{
			for (int x = 0; x < map.get_width(); x++)
			{
				SDL_Rect rect_src;
				const Tile& tile = tile_map[y][x];

				const SDL_Rect& rect_dst =
				{
					x * SIZE_TILE, y * SIZE_TILE,
					SIZE_TILE, SIZE_TILE
				};

				rect_src =
				{
					(tile.terrian % num_tile_single_line) * SIZE_TILE,
					(tile.terrian / num_tile_single_line) * SIZE_TILE,
					SIZE_TILE, SIZE_TILE
				};
				SDL_RenderCopy(renderer, tex_tile_set, &rect_src, &rect_dst);

				if (tile.decoration >= 0)
				{
					rect_src =
					{
						(tile.decoration % num_tile_single_line) * SIZE_TILE,
						(tile.decoration / num_tile_single_line) * SIZE_TILE,
						SIZE_TILE, SIZE_TILE
					};
					SDL_RenderCopy(renderer, tex_tile_set, &rect_src, &rect_dst);
				}
			}
		}

		// 绘制家的纹理在地图上（在地图渲染完后）
		const SDL_Point& idx_home = map.get_idx_home();
		const SDL_Rect rect_dst =
		{
			idx_home.x * SIZE_TILE, idx_home.y * SIZE_TILE,
			SIZE_TILE, SIZE_TILE
		};
		SDL_RenderCopy(renderer, ResourcesManager::instance()->get_texture_pool().find(ResID::Tex_Home)->second, nullptr, &rect_dst);

		// 恢复渲染目标到默认（屏幕）
		SDL_SetRenderTarget(renderer, nullptr);

		return true;
	}

	// check_home：判断给定的瓦片索引是否是基地所在的瓦片
	bool check_home(const SDL_Point& idx_tile_selected)
	{
		static const Map& map = ConfigManager::instance()->map;
		static const SDL_Point& idx_home = map.get_idx_home();

		return (idx_home.x == idx_tile_selected.x && idx_home.y == idx_tile_selected.y);
	}

	// 把屏幕坐标转换为地图上的瓦片索引（返回是否在地图范围内）
	bool get_cursor_idx_tile(SDL_Point& idx_tile_selected, int screen_x, int screen_y) const
	{
		static const Map& map = ConfigManager::instance()->map;
		static const SDL_Rect& rect_tile_map = ConfigManager::instance()->rect_tile_map;

		if (screen_x < rect_tile_map.x || screen_x > rect_tile_map.x + rect_tile_map.w
			|| screen_y	 < rect_tile_map.y || screen_y > rect_tile_map.x + rect_tile_map.h)
			return false;

		idx_tile_selected.x = std::min((screen_x - rect_tile_map.x) / SIZE_TILE, (int)map.get_width() - 1);
		idx_tile_selected.y = std::min((screen_y - rect_tile_map.y) / SIZE_TILE, (int)map.get_height() - 1);

		return true;
	}

	// 判断当前瓦片是否允许放塔：没有装饰、没有方向、没有已有塔
	bool can_place_tower(const SDL_Point& idx_tile_selected) const
	{
		static const Map& map = ConfigManager::instance()->map;
		const Tile& tile = map.get_tile_map()[idx_tile_selected.y][idx_tile_selected.x];

		return (tile.decoration < 0 && tile.direction == Tile::Direction::None && !tile.has_tower);
	}

	// 根据瓦片索引计算该瓦片的中心屏幕坐标（像素）
	void get_selected_tile_center_pos(SDL_Point& pos, const SDL_Point& idx_tile_selected) const
	{
		static const SDL_Rect& rect_tile_map = ConfigManager::instance()->rect_tile_map;

		pos.x = rect_tile_map.x + idx_tile_selected.x * SIZE_TILE + SIZE_TILE / 2;
		pos.y = rect_tile_map.y + idx_tile_selected.y * SIZE_TILE + SIZE_TILE / 2;
	}

	// 绘制右上角的 FPS
	// (removed - SettingsPanel no longer supports FPS setting)

};

#endif // !_GAME_MANAGER_H_
