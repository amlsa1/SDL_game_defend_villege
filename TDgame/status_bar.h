#pragma once
#ifndef _STATUS_BAR_H_
#define _STATUS_BAR_H_

#include "coin_manager.h" // 管理金币数量的单例
#include "home_manager.h" // 管理家/基地产生的生命值（HP）
#include "resources_manager.h" // 资源管理器，拿贴图、字体等
#include "player_manager.h" // 管理玩家状态（MP 等）

#include <SDL.h>
#include <string>
#include <SDL2_gfxPrimitives.h>

// 状态栏（StatusBar）
// 说明：
// 这个类负责在界面上显示玩家和基地的状态信息，比如：
// - 家的头像和血量（用心形图标表示）
// - 金币图标和当前金币数
// - 玩家头像和魔力值（MP）条
// 它不处理输入，只负责每帧更新显示的文本纹理并绘制各个 UI 元素。
class StatusBar
{
public:
	StatusBar() = default;
	~StatusBar() = default;

	// 设置状态栏的左上角位置（x,y）
	void set_position(int x, int y)
	{
		position.x = x, position.y = y; // 简单赋值
	}

	// 更新函数：重新生成显示金币数量的文本纹理
	// 说明：每帧调用 on_update 会获取当前金币数，渲染到 Surface，再转成 Texture 以便绘制
	void on_update(SDL_Renderer* renderer)
	{
		// 从资源管理器拿主字体（用于渲染文本），只做一次查找
		static TTF_Font* font = ResourcesManager::instance()->get_font_pool().find(ResID::Font_Main)->second;

		// 先把之前创建的文本纹理销毁，避免内存泄漏（如果为 nullptr 则 SDL_DestroyTexture 安全忽略）
		SDL_DestroyTexture(tex_text_background);
		tex_text_background = nullptr;
		SDL_DestroyTexture(tex_text_foreground);
		tex_text_foreground = nullptr;

		// 把当前金币数转成字符串，用于绘制
		std::string str_val = std::to_string((int)CoinManager::instance()->get_current_coin_num());
		// 先用较暗的颜色绘制一份作为文字阴影/背景
		SDL_Surface* suf_text_background = TTF_RenderText_Blended(font, str_val.c_str(), color_text_background);
		// 再用亮色绘制前景文字
		SDL_Surface* suf_text_foreground = TTF_RenderText_Blended(font, str_val.c_str(), color_text_foreground);

		// 记录生成文本的尺寸（用于渲染时对齐）
		width_text = suf_text_background->w, height_text = suf_text_background->h;

		// 把 Surface 转换为 Texture（GPU 可用），以便后续 SDL_RenderCopy 绘制
		tex_text_background = SDL_CreateTextureFromSurface(renderer, suf_text_background);
		tex_text_foreground = SDL_CreateTextureFromSurface(renderer, suf_text_foreground);

		// 释放 Surface，因为不再需要它们
		SDL_FreeSurface(suf_text_background);
		SDL_FreeSurface(suf_text_foreground);
	}

	// 渲染函数：在给定渲染器上绘制状态栏的所有元素
	void on_render(SDL_Renderer* renderer)
	{
		static SDL_Rect rect_dst; // 临时用的矩形，复用以减少栈分配
		// 从资源管理器里找到需要的静态纹理（只查找一次）
		static const ResourcesManager::TexturePool& tex_pool = ResourcesManager::instance()->get_texture_pool();
		static SDL_Texture* tex_coin = tex_pool.find(ResID::Tex_UICoin)->second; // 金币图标
		static SDL_Texture* tex_heart = tex_pool.find(ResID::Tex_UIHeart)->second; // 心形（生命）图标
		static SDL_Texture* tex_home_avatar = tex_pool.find(ResID::Tex_UIHomeAvatar)->second; // 家的头像
		static SDL_Texture* tex_player_avatar = tex_pool.find(ResID::Tex_UIPlayerAvatar)->second; // 玩家头像

		// 绘制家的头像（左侧第一个大图），位置是 position 指定的左上角
		rect_dst.x = position.x, rect_dst.y = position.y;
		rect_dst.w = 78, rect_dst.h = 78; // 家的头像尺寸固定为 78x78
		SDL_RenderCopy(renderer, tex_home_avatar, nullptr, &rect_dst);

		// 绘制当前家的生命：用心形图标表示，多颗心横向排列
		for (int i = 0; i < (int)HomeManager::instance()->get_current_hp_num(); i++)
		{
			// 每个心图的 x 位置：家的头像右侧 + 15 的间距 + i*(心宽 + 间距)
			rect_dst.x = position.x + 78 + 15 + i * (32 + 2);
			rect_dst.y = position.y;
			rect_dst.w = 32, rect_dst.h = 32; // 心的尺寸 32x32
			SDL_RenderCopy(renderer, tex_heart, nullptr, &rect_dst);
		}

		// 绘制金币图标（放在心形图下面靠左的位置）
		rect_dst.x = position.x + 78 + 15;
		rect_dst.y = position.y + 78 - 32; // 放到头像底部内侧位置
		rect_dst.w = 32, rect_dst.h = 32;
		SDL_RenderCopy(renderer, tex_coin, nullptr, &rect_dst);

		// 绘制金币数量文本：先绘制阴影/背景，再绘制前景，制造立体效果
		rect_dst.x += 32 + 10 + offset_shadow.x; // 文本 x：金币图右侧 + 10 的间距 + 阴影偏移
		rect_dst.y = rect_dst.y + (32 - height_text) / 2 + offset_shadow.y; // 纵向居中并加上阴影偏移
		rect_dst.w = width_text, rect_dst.h = height_text;
		SDL_RenderCopy(renderer, tex_text_background, nullptr, &rect_dst); // 绘制阴影文本

		// 绘制前景文本，位置向上左偏移一个阴影偏移量，以覆盖在阴影上形成立体效果
		rect_dst.x -= offset_shadow.x;
		rect_dst.y -= offset_shadow.y;
		SDL_RenderCopy(renderer, tex_text_foreground, nullptr, &rect_dst);

		// 绘制玩家的头像（放在家的下面居中位置）
		rect_dst.x = position.x + (78 - 65) / 2; // 使玩家头像在家头像下方居中
		rect_dst.y = position.y + 78 + 5; // 在家头像下方 5px 的空隙
		rect_dst.w = 65, rect_dst.h = 65; // 玩家头像尺寸 65x65
		SDL_RenderCopy(renderer, tex_player_avatar, nullptr, &rect_dst);

		// 绘制玩家的 MP 条（魔力条），在玩家头像右侧
		rect_dst.x = position.x + 78 + 15; // MP 条左上角 x
		rect_dst.y += 10; // MP 条 y 比头像稍微低一些
		roundedBoxRGBA(renderer, rect_dst.x, rect_dst.y, rect_dst.x + width_mp_bar, rect_dst.y + height_mp_bar, 4,
			color_mp_bar_background.r, color_mp_bar_background.g, color_mp_bar_background.b, color_mp_bar_background.a);

		// 内部再绘制前景（当前 MP 的填充部分），先偏移以保留边框
		rect_dst.x += width_border_mp_bar;
		rect_dst.y += width_border_mp_bar;
		rect_dst.w = width_mp_bar - 2 * width_border_mp_bar;
		rect_dst.h = height_mp_bar - 2 * width_border_mp_bar;
		double process = PlayerManager::instance()->get_current_mp() / 100; // 假设 MP 范围是 0..100
		roundedBoxRGBA(renderer, rect_dst.x, rect_dst.y, rect_dst.x + (int)(rect_dst.w * process), rect_dst.y + rect_dst.h, 2,
			color_mp_bar_foredground.r, color_mp_bar_foredground.g, color_mp_bar_foredground.b, color_mp_bar_foredground.a);
	}

private:
	const int size_heart = 32; // 心形图标大小（未直接使用，这里是个常量备忘）
	const int width_mp_bar = 200; // MP 条总宽度
	const int height_mp_bar = 20; // MP 条高度
	const int width_border_mp_bar = 4; // MP 条边框宽度
	const SDL_Point offset_shadow = { 2, 2 }; // 文本阴影偏移
	const SDL_Color color_text_background = { 175, 175, 175, 255 }; // 文本阴影颜色
	const SDL_Color color_text_foreground = { 255, 255, 255, 255 }; // 文本前景颜色
	const SDL_Color color_mp_bar_background = { 48, 40, 51, 255 }; // MP 条背景颜色
	const SDL_Color color_mp_bar_foredground = { 144, 121, 173, 255 }; // MP 条前景颜色

private:
	SDL_Point position = { 0 }; // 状态栏左上角位置
	int width_text = 0, height_text = 0; // 当前金币文本的宽度和高度
	SDL_Texture* tex_text_background = nullptr; // 文本阴影纹理
	SDL_Texture* tex_text_foreground = nullptr; // 文本前景纹理

};

#endif // !_STATUS_BAR_H_
