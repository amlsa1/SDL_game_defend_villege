#ifndef _ENEMY_MANAGER_H_
#define _ENEMY_MANAGER_H_

#include "enemy.h"
#include "manager.h"
#include "config_manager.h"
#include "home_manager.h"
#include "slim_enemy.h"
#include "king_slim_enemy.h"
#include "skeleton_enemy.h"
#include "goblin_enemy.h"
#include "goblin_priest_enemy.h"
#include "bullet_manager.h"
#include "coin_manager.h"

#include <vector>
#include <SDL.h>

// EnemyManager：管理场上所有敌人的单例类
// 口语化详细说明：
// - 这是一个全局单例，负责创建、更新、渲染、碰撞检测以及销毁所有 Enemy 对象。
// - 它同时负责处理敌人与基地（home）的碰撞判定、子弹与敌人的碰撞判定、以及死亡后金币掉落（通过 CoinManager）。
// - 所有 Enemy 对象由这里 new 出来并由这里统一 delete（生命周期由 EnemyManager 拥有）。
// - 注意并发：此类没有线程安全保护，假如你的游戏在多个线程中同时访问敌人列表，需要外部加锁。
class EnemyManager : public Manager<EnemyManager>
{
	friend class Manager<EnemyManager>; // 让基类能访问受保护构造函数（用于单例）

public:
	typedef std::vector<Enemy*> EnemyList; // 类型别名，方便引用

public:
	// 每帧更新逻辑：更新敌人、处理与基地/子弹的碰撞、移除无效敌人
	void on_update(double delta)
	{
		// 让每个敌人做自己的更新（移动、AI、动画等）
		for (Enemy* enemy : enemy_list)
			enemy->on_update(delta);

		// 处理敌人到达基地的判定（如果到达则对基地造成伤害并把敌人标记为无效）
		process_home_collision();

		// 处理每个子弹与敌人的碰撞（造成伤害、触发子弹爆炸效果等）
		process_bullet_collision();

		// 最后移除那些被标记为可删除（无效或死亡）的敌人对象，释放内存
		remove_invalid_enemy();
	}

	// 渲染所有敌人（按列表顺序逐个渲染）
	void on_render(SDL_Renderer* renderer)
	{
		for (Enemy* enemy : enemy_list)
			enemy->on_render(renderer);
	}

	// 在指定出生点生成一个敌人，类型由 EnemyType 决定
	// idx_spawn_point 是一个索引，用于在地图的生成点/路径表中查找起始坐标和路径
	void spawn_enemy(EnemyType type, int idx_spawn_point)
	{
		static Vector2 position; // 临时变量，用于设置敌人的出生坐标
		static const SDL_Rect& rect_tile_map = ConfigManager::instance()->rect_tile_map; // 地图像素区域
		static const Map::SpawnerRoutePool& spawner_route_pool
			= ConfigManager::instance()->map.get_idx_spawner_pool(); // 地图中保存的出生点到路线映射

		// 在 spawner_route_pool 中查找对应的出生点，找不到则不生成
		const auto& itor = spawner_route_pool.find(idx_spawn_point);
		if (itor == spawner_route_pool.end())
			return;

		Enemy* enemy = nullptr; // 将要创建的敌人指针

		// 根据 EnemyType 创建具体的敌人子类实例
		switch (type)
		{
		case EnemyType::Slim:
			enemy = new SlimEnemy();
			break;
		case EnemyType::KingSlim:
			enemy = new KingSlimeEnemy();
			break;
		case EnemyType::Skeleton:
			enemy = new SkeletonEnemy();
			break;
		case EnemyType::Goblin:
			enemy = new GoblinEnemy();
			break;
		case EnemyType::GoblinPriest:
			enemy = new GoblinPriestEnemy();
			break;
		default:
			enemy = new SlimEnemy(); // 容错，未知类型退化为 Slim
			break;
		}

		// 给敌人绑定一个技能释放回调（例如牧师的治疗技能）
		// 这里使用 lambda，捕获 by reference 外部的 enemy_list 等，这样技能触发时可以遍历当前所有敌人并施加效果
		enemy->set_on_skill_released(
			[&](Enemy* enemy_src)
			{
				double recover_raduis = enemy_src->get_recover_radius();
				if (recover_raduis < 0) return; // 负值表示没有群体恢复效果

				const Vector2 pos_src = enemy_src->get_position(); // 技能源点
				for (Enemy* enemy_dst : enemy_list)
				{
					const Vector2& pos_dst = enemy_dst->get_position();
					double distance = (pos_dst - pos_src).length();
					// 如果目标敌人在技能半径内，则增加生命值
					if (distance <= recover_raduis)
						enemy_dst->increase_hp(enemy_src->get_recover_intensity());
				}
			});

		// 计算敌人的起始像素坐标：路点的第一个索引作为出生点
		const Route::IdxList& idx_list = itor->second.get_idx_list();
		position.x = rect_tile_map.x + idx_list[0].x * SIZE_TILE + SIZE_TILE / 2; // 中心点 x
		position.y = rect_tile_map.y + idx_list[0].y * SIZE_TILE + SIZE_TILE / 2; // 中心点 y

		enemy->set_position(position); // 设置敌人位置
		enemy->set_route(&itor->second); // 把该出生点对应的路线赋给敌人（敌人会沿路行走）

		enemy_list.push_back(enemy); // 把新敌人加入管理列表，由管理器负责后续生命周期
	}

	// 检查当前场上是否已清空敌人（没有敌人时返回 true）
	bool check_cleared()
	{
		return enemy_list.empty();
	}

	// 获取内部敌人列表的引用（只读或遍历用），外部不要修改此容器的内容或手动 delete 元素
	EnemyManager::EnemyList& get_enemy_list()
	{
		return enemy_list;
	}

protected:
	EnemyManager() = default; // 受保护构造函数，单例由 Manager 创建

	~EnemyManager()
	{
		// 析构时删除所有仍在列表中的敌人，避免内存泄漏（如果单例被销毁）
		for (Enemy* enemy : enemy_list)
			delete enemy;
	}

private:
	EnemyList enemy_list; // 内部保存的敌人指针列表，管理器拥有这些对象的所有权

private:
	// 处理敌人到达基地的碰撞与后果
	void process_home_collision()
	{
		// 先从配置里拿家（home）所在的地图索引和地图像素矩形
		static const SDL_Point& idx_home = ConfigManager::instance()->map.get_idx_home();
		static const SDL_Rect& rect_tile_map = ConfigManager::instance()->rect_tile_map;
		// 计算 home 瓦片的左上角像素位置
		static const Vector2 position_home_tile =
		{
			(double)rect_tile_map.x + idx_home.x * SIZE_TILE,
			(double)rect_tile_map.y + idx_home.y * SIZE_TILE
		};

		// 遍历所有敌人，检测是否进入 home 对应的瓦片区域
		for (Enemy* enemy : enemy_list)
		{
			if (enemy->can_remove()) continue; // 已标记为可删除（例如死亡）的敌人忽略

			const Vector2& position = enemy->get_position(); // 敌人中心坐标

			// 判断敌人的中心点是否落在 home 瓦片的矩形范围内（这里用简单的包围盒检测）
			if (position.x >= position_home_tile.x
				&& position.y >= position_home_tile.y
				&& position.x <= position_home_tile.x + SIZE_TILE
				&& position.y <= position_home_tile.y + SIZE_TILE)
			{
				// 如果碰到基地：标记敌人为无效（稍后会被删除）并造成基地生命扣除
				enemy->make_invalid();

				HomeManager::instance()->decrease_hp(enemy->get_damage()); // 对家造成伤害
			}
		}
	}

	// 处理子弹与敌人的碰撞检测与伤害应用
	void process_bullet_collision()
	{
		// 拿到 BulletManager 管理的所有子弹列表（注意这是引用）
		static BulletManager::BulletList& bullet_list
			= BulletManager::instance()->get_bullet_list();

		// 遍历每个敌人，并对每个敌人遍历每个子弹进行碰撞检测（简单包围盒/点检测）
		for (Enemy* enemy : enemy_list)
		{
			if (enemy->can_remove()) continue; // 已无效则跳过

			const Vector2& size_enemy = enemy->get_size();
			const Vector2& pos_enemy = enemy->get_position();

			for (Bullet* bullet : bullet_list)
			{
				if (!bullet->can_collide()) continue; // 如果子弹不可碰撞（已爆炸或无效）就跳过

				const Vector2& pos_bullet = bullet->get_position();

				// 简单的 AABB / 点在矩形检测：判断子弹点是否在敌人的包围盒内
				if (pos_bullet.x >= pos_enemy.x - size_enemy.x / 2
					&& pos_bullet.y >= pos_enemy.y - size_enemy.y / 2
					&& pos_bullet.x <= pos_enemy.x + size_enemy.x / 2
					&& pos_bullet.y <= pos_enemy.y + size_enemy.y / 2)
				{
					// 命中：根据子弹的伤害范围决定是单体伤害还是范围伤害
					double damage = bullet->get_damage();
					double damage_range = bullet->get_damage_range();
					if (damage_range < 0)
					{
						// 负值表示无范围伤害，仅对当前敌人造成伤害
						enemy->decrease_hp(damage);
						if (enemy->can_remove())
							// 如果这个敌人死了，尝试按敌人的奖励比例生成金币道具
							try_spawn_coin_prop(pos_enemy, enemy->get_reward_ratio());
					}
					else
					{
						// 有范围伤害：遍历所有敌人，距离在 damage_range 内的都受到伤害
						for (Enemy* target_enemy : enemy_list)
						{
							const Vector2& pos_target_enemy = target_enemy->get_position();
							if ((pos_target_enemy - pos_bullet).length() <= damage_range)
							{
								target_enemy->decrease_hp(damage);
								if (target_enemy->can_remove())
									try_spawn_coin_prop(pos_target_enemy, enemy->get_reward_ratio());
							}
						}
					}

					// 告知子弹它已命中某个敌人（子弹可能根据类型执行爆炸、消失或穿透逻辑）
					bullet->on_collide(enemy);
				}
			}
		}
	}

	// 移除并 delete 那些被标记为可删除的敌人，释放内存
	void remove_invalid_enemy()
	{
		enemy_list.erase(std::remove_if(enemy_list.begin(), enemy_list.end(),
			[](const Enemy* enemy)
			{
				bool deletable = enemy->can_remove();
				if (deletable) delete enemy; // 释放内存
				return deletable; // 返回 true 表示 remove_if 要移除该元素
			}), enemy_list.end());
	}

	// 根据给定的位置和概率 ratio 尝试生成一个金币道具
	void try_spawn_coin_prop(const Vector2& position, double ratio)
	{
		static CoinManager* instance = CoinManager::instance(); // 取得金币管理单例

		// 用随机数和传入的概率比较，决定是否生成道具
		if ((double)(rand() % 100) / 100 <= ratio)
			instance->spawn_coin_prop(position);
	}

};

#endif // !_ENEMY_MANAGER_H_
