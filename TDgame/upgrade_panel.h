#pragma once
#ifndef _UPGRADE_PANEL_H_
#define _UPGRADE_PANEL_H_

#include "panel.h"
#include "tower_manager.h"
#include "resources_manager.h"

// 升级面板（UpgradePanel）
// 说明：
// - 继承自 Panel，用于在已经放置的塔上进行升级操作。
// - 面板包含三个区域（上/左/右），分别对应三种塔的升级（斧手/弓手/炮手）。
// - 在 on_update 中会查询当前各塔的升级花费，并在悬停时显示。
// - 点击某个区域会尝试消耗金币并调用 TowerManager 的升级接口。
class UpgradePanel : public Panel
{
public:
	UpgradePanel()
	{
		// 从资源管理器获取面板贴图（idle / hovered）
		const ResourcesManager::TexturePool& texture_pool
			= ResourcesManager::instance()->get_texture_pool();

		tex_idle = texture_pool.find(ResID::Tex_UIUpgradeIdle)->second;
		tex_hovered_top = texture_pool.find(ResID::Tex_UIUpgradeHoveredTop)->second;
		tex_hovered_left = texture_pool.find(ResID::Tex_UIUpgradeHoveredLeft)->second;
		tex_hovered_right = texture_pool.find(ResID::Tex_UIUpgradeHoveredRight)->second;
	}

	~UpgradePanel() = default;

	// 更新：查询当前各塔的升级花费（由 TowerManager 提供）
	// 说明：Panel::on_update 会根据 hovered_target 使用 val_* 来生成文本显示
	void on_update(SDL_Renderer* renderer)
	{
		static TowerManager* instance = TowerManager::instance();

		val_top = (int)instance->get_upgrade_cost(TowerType::Axeman);
		val_left = (int)instance->get_upgrade_cost(TowerType::Archer);
		val_right = (int)instance->get_upgrade_cost(TowerType::Gunner);

		Panel::on_update(renderer);
	}

protected:
	// 点击上方区域：尝试升级斧手塔
	void on_click_top_area() override
	{
		CoinManager* instance = CoinManager::instance();

		// 检查是否允许升级（val > 0）且玩家是否有足够金币
		if (val_top > 0 && val_top <= instance->get_current_coin_num())
		{
			TowerManager::instance()->upgrade_tower(TowerType::Axeman);
			instance->decrease_coin(val_top);
		}
	}

	// 点击左侧区域：尝试升级弓手塔
	void on_click_left_area() override
	{
		CoinManager* instance = CoinManager::instance();

		if (val_left > 0 && val_left <= instance->get_current_coin_num())
		{
			TowerManager::instance()->upgrade_tower(TowerType::Archer);
			instance->decrease_coin(val_left);
		}
	}

	// 点击右侧区域：尝试升级炮手塔
	void on_click_right_area() override
	{
		CoinManager* instance = CoinManager::instance();

		if (val_right > 0 && val_right <= instance->get_current_coin_num())
		{
			TowerManager::instance()->upgrade_tower(TowerType::Gunner);
			instance->decrease_coin(val_right);
		}
	}

};


#endif // !_UPGRADE_PANEL_H_
