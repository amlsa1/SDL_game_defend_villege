#ifndef _PANEL_H_
#define _PANEL_H_

#include "tile.h"
#include "resources_manager.h"

#include <SDL.h>
#include <string>

// 面板基类：负责处理鼠标输入、渲染面板及显示三个可交互区域（上/左/右）
// 说明：
// - 这个类不是具体的面板，而是其它具体面板（例如放置面板、升级面板）的抽象基类。
// - 它管理面板的显示、光标高亮、按钮区域检测、以及在鼠标悬停时显示数值文本。
// - 具体在点击各区域时要做的操作由子类通过重写 on_click_* 系列方法来实现。
class Panel
{
public:
	Panel()
	{
		// 从资源管理器里拿选择光标的贴图（只取一次）
		tex_select_cursor = ResourcesManager::instance()->get_texture_pool().find(ResID::Tex_UISelectCursor)->second;
	}

	~Panel()
	{
		// 销毁在运行时创建的纹理（如果有）
		SDL_DestroyTexture(tex_text_background);
		SDL_DestroyTexture(tex_text_foreground);
	}

	// 让面板可见（显示）
	void show()
	{
		visible = true;
	}

	// 设置当前选择的瓦片索引（用于子类在处理放置时使用）
	void set_idx_tile(const SDL_Point& idx)
	{
		idx_tile_selected = idx;
	}

	// 设置面板中心位置（屏幕坐标），所有绘制基于这个点计算
	void set_center_pos(const SDL_Point& pos)
	{
		center_pos = pos;
	}

	// 处理输入事件（鼠标移动、点击等）
	// 说明：
	// - 鼠标移动时检测是否进入上/左/右任一按钮区域，并设置 hovered_target
	// - 鼠标松开（左键）时，根据当前 hovered_target 调用对应的 on_click_* 回调
	// - 点击后面板会自动隐藏（visible = false）
	void on_input(const SDL_Event& event)
	{
		if (!visible) return;

		switch (event.type)
		{
		case SDL_MOUSEMOTION:
		{
			SDL_Point pos_cursor = { event.motion.x, event.motion.y };
			SDL_Rect rect_target = { 0, 0, size_button, size_button };

			// 计算上方按钮的屏幕矩形并检测鼠标是否在其中
			rect_target.x = center_pos.x - width / 2 + offset_top.x;
			rect_target.y = center_pos.y - width / 2 + offset_top.y;
			if (SDL_PointInRect(&pos_cursor, &rect_target))
			{
				hovered_target = HoveredTarget::Top;
				return;
			}

			// 左侧按钮
			rect_target.x = center_pos.x - width / 2 + offset_left.x;
			rect_target.y = center_pos.y - width / 2 + offset_left.y;
			if (SDL_PointInRect(&pos_cursor, &rect_target))
			{
				hovered_target = HoveredTarget::Left;
				return;
			}

			// 右侧按钮
			rect_target.x = center_pos.x - width / 2 + offset_right.x;
			rect_target.y = center_pos.y - width / 2 + offset_right.y;
			if (SDL_PointInRect(&pos_cursor, &rect_target))
			{
				hovered_target = HoveredTarget::Right;
				return;
			}

			hovered_target = HoveredTarget::None; // 未悬停任何区域
		}
		break;
		case SDL_MOUSEBUTTONUP:
		{
			switch (hovered_target)
			{
			case Panel::HoveredTarget::Top:
				on_click_top_area();
				break;
			case Panel::HoveredTarget::Left:
				on_click_left_area();
				break;
			case Panel::HoveredTarget::Right:
				on_click_right_area();
				break;
			}

			// 在点击任一区域后自动隐藏面板（行为约定）
			visible = false;
		}
		break;
		default:
			break;
		}
	}

	// 更新面板状态（例如当鼠标悬停时生成显示文本纹理）
	// 注意：子类可以覆盖此方法，在调用基类逻辑前更新 val_top/left/right
	virtual void on_update(SDL_Renderer* renderer)
	{
		static TTF_Font* font = ResourcesManager::instance()->get_font_pool().find(ResID::Font_Main)->second;

		if (hovered_target == HoveredTarget::None)
			return; // 未悬停则不需要生成文本纹理

		int val = 0;
		switch (hovered_target)
		{
		case Panel::HoveredTarget::Top:
			val = val_top;
			break;
		case Panel::HoveredTarget::Left:
			val = val_left;
			break;
		case Panel::HoveredTarget::Right:
			val = val_right;
			break;
		}

		// 先销毁旧的文本纹理，避免内存泄漏
		SDL_DestroyTexture(tex_text_background);
		tex_text_background = nullptr;
		SDL_DestroyTexture(tex_text_foreground);
		tex_text_foreground = nullptr;

		// 如果 val < 0 则表示达到最大等级，显示 "MAX"，否则显示数值
		std::string str_val = val < 0 ? "MAX" : std::to_string(val);
		SDL_Surface* suf_text_background = TTF_RenderText_Blended(font, str_val.c_str(), color_text_background);
		SDL_Surface* suf_text_foreground = TTF_RenderText_Blended(font, str_val.c_str(), color_text_foreground);

		width_text = suf_text_background->w, height_text = suf_text_background->h;
		tex_text_background = SDL_CreateTextureFromSurface(renderer, suf_text_background);
		tex_text_foreground = SDL_CreateTextureFromSurface(renderer, suf_text_foreground);

		SDL_FreeSurface(suf_text_background);
		SDL_FreeSurface(suf_text_foreground);
	}

	// 渲染面板（包含选择光标、面板贴图和悬停时的文本）
	virtual void on_render(SDL_Renderer* renderer)
	{
		if (!visible) return;

		// 绘制选择光标（瓦片周围的高亮）
		SDL_Rect rect_dst_cursor =
		{
			center_pos.x - SIZE_TILE / 2,
			center_pos.y - SIZE_TILE / 2,
			SIZE_TILE, SIZE_TILE
		};
		SDL_RenderCopy(renderer, tex_select_cursor, nullptr, &rect_dst_cursor);

		// 面板背景矩形
		SDL_Rect rect_dst_panel =
		{
			center_pos.x - width / 2,
			center_pos.y - height / 2,
			width, height
		};

		SDL_Texture* tex_panel = nullptr;
		switch (hovered_target)
		{
		case Panel::HoveredTarget::None:
			tex_panel = tex_idle;
			break;
		case Panel::HoveredTarget::Top:
			tex_panel = tex_hovered_top;
			break;
		case Panel::HoveredTarget::Left:
			tex_panel = tex_hovered_left;
			break;
		case Panel::HoveredTarget::Right:
			tex_panel = tex_hovered_right;
			break;
		}

		SDL_RenderCopy(renderer, tex_panel, nullptr, &rect_dst_panel);

		if (hovered_target == HoveredTarget::None)
			return; // 没有悬停则不渲染数值文字

		SDL_Rect rect_dst_text;

		// 文本阴影（背景）先绘制，再绘制前景文字，产生浮雕效果
		rect_dst_text.x = center_pos.x - width_text / 2 + offset_shadow.x;
		rect_dst_text.y = center_pos.y + height / 2 + offset_shadow.y;
		rect_dst_text.w = width_text, rect_dst_text.h = height_text;
		SDL_RenderCopy(renderer, tex_text_background, nullptr, &rect_dst_text);

		rect_dst_text.x -= offset_shadow.x;
		rect_dst_text.y -= offset_shadow.y;
		SDL_RenderCopy(renderer, tex_text_foreground, nullptr, &rect_dst_text);
	}

protected:
	// 表示当前鼠标悬停的是哪个目标区域
	enum class HoveredTarget
	{
		None,
		Top,
		Left,
		Right
	};

protected:
	bool visible = false; // 面板是否可见
	SDL_Point idx_tile_selected; // 当前选择的瓦片索引
	SDL_Point center_pos = { 0 }; // 面板中心屏幕坐标
	SDL_Texture* tex_idle = nullptr; // 未悬停时面板贴图
	SDL_Texture* tex_hovered_top = nullptr; // 悬停顶部时的贴图
	SDL_Texture* tex_hovered_left = nullptr; // 悬停左侧时的贴图
	SDL_Texture* tex_hovered_right = nullptr; // 悬停右侧时的贴图
	SDL_Texture* tex_select_cursor = nullptr; // 选择光标贴图
	int val_top = 0, val_left = 0, val_right = 0; // 三个区域显示的数值（或 -1 表示 MAX）
	HoveredTarget hovered_target = HoveredTarget::None; // 当前悬停目标

protected:
	// 子类必须实现点击处理逻辑（上/左/右）
	virtual void on_click_top_area() = 0;
	virtual void on_click_left_area() = 0;
	virtual void on_click_right_area() = 0;

private:
	const int size_button = 48; // 按钮检测区域大小（正方形）
	const int width = 144, height = 144; // 面板宽高
	// 三个按钮相对于面板左上角的偏移（用于计算检测矩形）
	const SDL_Point offset_top = { 48, 6 };
	const SDL_Point offset_left = { 8, 80 };
	const SDL_Point offset_right = { 90, 80 };
	const SDL_Point offset_shadow = { 3, 3 }; // 文本阴影偏移
	const SDL_Color color_text_background = { 175, 175, 175, 255 };
	const SDL_Color color_text_foreground = { 255, 255, 255, 255 };

	int width_text = 0, height_text = 0; // 当前文本纹理宽高
	SDL_Texture* tex_text_background = nullptr; // 文本阴影纹理
	SDL_Texture* tex_text_foreground = nullptr; // 文本前景纹理
};

#endif // !_PANEL_H_

#pragma once
