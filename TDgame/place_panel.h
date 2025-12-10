#ifndef _PLACE_PANEL_H_
#define _PLACE_PANEL_H_

#include "panel.h"
#include "coin_manager.h"
#include "tower_manager.h"
#include "resources_manager.h"

#include <SDL2_gfxPrimitives.h>

// 放置面板（PlacePanel）
// 说明：
// - 这是从 Panel 继承的具体面板，专门用于在地图上放置塔。
		// - 面板包含三个可选项（上/左/右），分别对应不同类型的塔（斧手/弓手/炮手）。
		// - 当鼠标悬停到某个选项时，会显示该塔的花费（val_*）和攻击范围（reg_*）。
		// - 点击某个选项时，会尝试消耗金币并在当前选中的瓦片放置对应的塔。
class PlacePanel : public Panel
{
public:
	PlacePanel()
	{
		const ResourcesManager::TexturePool& texture_pool
			= ResourcesManager::instance()->get_texture_pool();

		tex_idle = texture_pool.find(ResID::Tex_UIPlaceIdle)->second;
		tex_hovered_top = texture_pool.find(ResID::Tex_UIPlaceHoveredTop)->second;
		tex_hovered_left = texture_pool.find(ResID::Tex_UIPlaceHoveredLeft)->second;
		tex_hovered_right = texture_pool.find(ResID::Tex_UIPlaceHoveredRight)->second;
	}

	~PlacePanel() = default;

	// 更新：从 TowerManager 获取当前放置花费和伤害范围并保存
	void on_update(SDL_Renderer* renderer) override
	{
		static TowerManager* instance = TowerManager::instance();

		// 从塔管理器里读取三种塔的放置价格
		val_top = (int)instance->get_place_cost(TowerType::Axeman);
		val_left = (int)instance->get_place_cost(TowerType::Archer);
		val_right = (int)instance->get_place_cost(TowerType::Gunner);

		// 读取三种塔的攻击范围（以像素为单位，乘以瓦片尺寸）
		reg_top = (int)instance->get_damage_range(TowerType::Axeman) * SIZE_TILE;
		reg_left = (int)instance->get_damage_range(TowerType::Archer) * SIZE_TILE;
		reg_right = (int)instance->get_damage_range(TowerType::Gunner) * SIZE_TILE;

		// 调用基类处理（会在悬停时生成文本纹理）
		Panel::on_update(renderer);
	}

	// 渲染：在渲染面板前先渲染当前悬停塔的攻击范围圈（如果有）
	void on_render(SDL_Renderer* renderer) override
	{
		if (!visible) return;

		int reg = 0;
		switch (hovered_target)
		{
		case Panel::HoveredTarget::Top:
			reg = reg_top; // 斧手范围
			break;
		case Panel::HoveredTarget::Left:
			reg = reg_left; // 弓手范围
			break;
		case Panel::HoveredTarget::Right:
			reg = reg_right; // 炮手范围
			break;
		}

		// 如果范围大于 0，则绘制范围的填充和描边（半透明）
		if (reg > 0)
		{
			filledCircleRGBA(renderer, center_pos.x, center_pos.y, reg,
				color_region_content.r, color_region_content.g, color_region_content.b, color_region_content.a);
			aacircleRGBA(renderer, center_pos.x, center_pos.y, reg,
				color_region_frame.r, color_region_frame.g, color_region_frame.b, color_region_frame.a);
		}

		// 渲染面板本体（基类负责贴图和文本）
		Panel::on_render(renderer);
	}

protected:
	// 点击上方区域：尝试放置斧手塔
	void on_click_top_area() override
	{
		CoinManager* instance = CoinManager::instance();

		if (val_top <= instance->get_current_coin_num())
		{
			// 放置塔并减少金币
			TowerManager::instance()->place_tower(TowerType::Axeman, idx_tile_selected);
			instance->decrease_coin(val_top);
		}
	}

	// 点击左侧区域：尝试放置弓手塔
	void on_click_left_area() override
	{
		CoinManager* instance = CoinManager::instance();

		if (val_left <= instance->get_current_coin_num())
		{
			TowerManager::instance()->place_tower(TowerType::Archer, idx_tile_selected);
			instance->decrease_coin(val_left);
		}
	}

	// 点击右侧区域：尝试放置炮手塔
	void on_click_right_area() override
	{
		CoinManager* instance = CoinManager::instance();

		if (val_right <= instance->get_current_coin_num())
		{
			TowerManager::instance()->place_tower(TowerType::Gunner, idx_tile_selected);
			instance->decrease_coin(val_right);
		}
	}

private:
	// 攻击范围的边框和填充颜色（半透明）
	const SDL_Color color_region_frame = { 30, 80, 162, 175 };
	const SDL_Color color_region_content = { 0, 149, 217, 75 };

private:
	int reg_top = 0, reg_left = 0, reg_right = 0; // 三个塔的范围（像素）

};

#endif // !_PLACE_PANEL_H_
