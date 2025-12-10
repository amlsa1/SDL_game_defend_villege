#ifndef _ROUTE_H_
#define _ROUTE_H_

#include "tile.h"

#include <SDL.h>
#include <vector>

// Route 类：用于表示从某一生成点（spawner）沿地图上标记的方向一路走到主基地(home)的索引序列。
// 详细说明（逐步、面向新手）：
// - 场景：地图文件中的某些 tile 会在其字段中指定一个 direction（上、下、左、右）和一个 special_flag。
//   special_flag 为 0 表示这是主基地（home），>0 表示这是一个生成点（spawner），并且该值可作为生成点的 id。
// - Route 的目标：给定地图（TileMap）和生成点的索引（idx_origin），沿着每个 tile 上记录的 direction
//   一步步向前走，收集这些 tile 的索引，直到到达主基地（special_flag == 0）或者遇到终止条件。
// - 终止条件说明：
//     1) 索引越界（走出了地图范围），停止；
//     2) 下一步将进入一个已经访问过的 tile（检测到循环或重复），停止，避免无限循环；
//     3) 当前 tile 标记为主基地（special_flag == 0），把主基地所在的索引也加入列表后停止。
// - 注意：Route 的实现非常简单，是基于每个 tile 的 direction 字段直接“顺着”走，
//   因此它依赖于地图编辑器预先把每个生成点到主基地的方向都正确填写好（即每个 tile 上的 direction
//   指向下一步的 tile），而不是运行时做一次完整的寻路算法。

class Route
{
public:
	// IdxList：一个点（tile 索引）的列表，外部可以通过 get_idx_list() 获取并遍历
	typedef std::vector<SDL_Point> IdxList;

public:
	Route() = default;

	// 构造函数（核心逻辑）
	// 参数：
	//  - const TileMap& map: 地图数据（二维 Tile 矩阵），map[y][x] 的访问方式
	//  - const SDL_Point& idx_origin: 起点 tile 的索引（x,y），通常是一个生成点(spawner)
	// 作用：从起点开始，按当前 tile 的 direction 字段走到下一个 tile，逐步把每个 tile 的索引
	//      push_back 到 idx_list 中，直到遇到停止条件。
	Route(const TileMap& map, const SDL_Point& idx_origin)
	{
		// 取地图宽高（注意：map 的第一维是行 y，第二维是列 x）
		size_t width_map = map[0].size();
		size_t height_map = map.size();
		SDL_Point idx_next = idx_origin; // 下一个要处理的索引，初始化为起点

		while (true)
		{
			// 1) 索引越界检查：如果 x 或 y 超出地图边界，就停止
			if (idx_next.x >= width_map || idx_next.y >= height_map)
				break;

			// 2) 重复检查：如果该索引已经在 idx_list 中出现过，说明可能出现循环，停止以防死循环
			if (check_duplicate_idx(idx_next))
				break;
			else
				// 将当前索引加入结果列表
				idx_list.push_back(idx_next);

			bool is_next_dir_exist = true; // 标记是否存在下一个方向
			const Tile& tile = map[idx_next.y][idx_next.x];

			// 3) 如果当前 tile 的 special_flag==0，说明我们到达了主基地（home），把当前索引也加入后停止
			if (tile.special_flag == 0)
				break;

			// 4) 根据当前 tile 的 direction 字段决定下一步要访问的索引
			switch (tile.direction)
			{
			case Tile::Direction::Up:
				idx_next.y--; // 向上移动（y 减小）
				break;
			case Tile::Direction::Down:
				idx_next.y++; // 向下移动（y 增大）
				break;
			case Tile::Direction::Left:
				idx_next.x--; // 向左移动（x 减小）
				break;
			case Tile::Direction::Right:
				idx_next.x++; // 向右移动（x 增大）
				break;
			default:
				// 如果 direction 字段不是上述值（例如默认 0 或未指定），则认为没有下一个方向
				is_next_dir_exist = false;
				break;
			}

			// 如果没有下一个方向可走，则退出循环
			if (!is_next_dir_exist)
				break;
		}
	}

	~Route() = default;

	// get_idx_list: 返回完整的索引列表的常量引用，外部可遍历该列表以得到路径上的每个 tile 坐标
	const IdxList& get_idx_list() const
	{
		return idx_list;
	}

private:
	IdxList idx_list; // 存放路径上所有的 tile 索引（按访问顺序）

private:
	// check_duplicate_idx: 检查目标索引是否已经出现在 idx_list 中
	// 说明：这是一个简单的线性查找（O(n)），因为路径长度通常较短，这种实现足够且简单
	bool check_duplicate_idx(const SDL_Point& target_idx)
	{
		for (const SDL_Point& idx : idx_list)
		{
			if (idx.x == target_idx.x && idx.y == target_idx.y)
				return true; // 找到重复
			}

		return false; // 未找到重复
	}

};


#endif // !_ROUTE_H_
