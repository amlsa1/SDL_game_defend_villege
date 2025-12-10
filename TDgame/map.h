#ifndef _MAP_H_
#define _MAP_H_

#include "tile.h"
#include "route.h"

#include <SDL.h>
#include <string>
#include <fstream>
#include <sstream>
#include <unordered_map>

// Map 类负责加载并存储地图格子数据（TileMap），并根据地图中的特殊标记
// 生成一些运行时缓存（例如出生点/主基地位置、敌人生成点与路径 Route）。
//
// 主要职责：
// 1. 从 CSV 文件（或类似的文本文件）加载地图数据到内存结构 TileMap。
// 2. 提供访问接口以获取地图尺寸、地图数据、主基地坐标等信息。
// 3. 根据 tile 中的 special_flag 字段，生成 spawner 路径（SpawnerRoutePool），
//    供敌人生成与寻路使用。
// 4. 提供 place_tower 接口用于在地图上标记已放置的防御塔（直接修改 tile_map）。
//
// 注意：
// - 本类不负责渲染地图，只负责解析与数据管理。渲染使用生成的纹理或其它模块完成。
// - 地图文件格式约定：每一行代表一排 tile，tile 之间用逗号分隔。每个 tile 的字符串
//   使用反斜线 `\` 分隔多个数字字段，具体含义见 load_tile_from_string 的解析规则。
class Map
{
public:
	// SpawnerRoutePool：从 spawn point id 到对应 Route 的映射。
	// key (int): spawn point 的 id（由地图文件中的 special_flag 指定，除 0 外的值表示生成点 id），
	// value (Route): 从该生成点到主基地的一条路径（Route 对象封装了路径信息）。
	typedef std::unordered_map<int, Route> SpawnerRoutePool;

public:
	Map() = default;
	~Map() = default;

	// load: 从指定路径加载地图数据（CSV 格式），成功返回 true，否则返回 false。
	// 流程：
	//  1. 打开文件，按行读取（每行表示地图的一行 tiles）。
	//  2. 去除行首尾空白并跳过空行。
	//  3. 使用逗号分割行，获取每个 tile 的字符串表示，调用 load_tile_from_string 解析为 Tile 对象。
	//  4. 解析完成后把临时 tile_map_temp 保存到成员 tile_map，并调用 generate_map_cache 构建缓存（home 与 spawner route）。
	bool load(const std::string& path)
	{
		std::ifstream file(path);
		if (!file.good()) return false;

		TileMap tile_map_temp; // 临时容纳解析出来的地图数据，解析完毕再整体赋值

		int idx_x = -1, idx_y = -1;

		std::string str_line;
		while (std::getline(file, str_line))
		{
			// 去除行首行尾空白
			str_line = trim_str(str_line);
			if (str_line.empty())
				continue; // 跳过空行

			// 每读到一行，表示进入新的一行 tile（新的一行 y 索引）
			idx_x = -1, idx_y++;
			tile_map_temp.emplace_back(); // 在 tile_map_temp 中追加一行

			std::string str_tile;
			std::stringstream str_stream(str_line);
			// 以逗号为分隔符，逐个读取每个 tile 的字符串表示
			while (std::getline(str_stream, str_tile, ','))
			{
				idx_x++; // 当前 tile 的 x 索引（从0开始）
				// 在当前行末尾追加一个 Tile，并返回引用供解析填充
				tile_map_temp[idx_y].emplace_back();
				Tile& tile = tile_map_temp[idx_y].back();
				// 将 str_tile 解析到 Tile 结构中
				load_tile_from_string(tile, str_tile);
			}
		}

		file.close();

		// 基本验证：至少要有一行并且每行至少要有一个 tile
		if (tile_map_temp.empty() || tile_map_temp[0].empty())
			return false;

		// 将临时解析结果赋值到成员 tile_map
		tile_map = tile_map_temp;

		// 生成缓存：查找主基地位置与生成点并计算对应的 Route
		generate_map_cache();

		return true;
	}

	// 返回地图宽度（tile 数量, x 方向）
	size_t get_width() const
	{
		if (tile_map.empty())
			return 0;

		return tile_map[0].size();
	}

	// 返回地图高度（tile 数量, y 方向）
	size_t get_height() const
	{
		return tile_map.size();
	}

	// 获取整个 TileMap（只读引用）
	const TileMap& get_tile_map() const
	{
		return tile_map;
	}

	// 获取主基地的 tile 索引（SDL_Point，x,y）
	// 主基地在地图文件中由 special_flag==0 的 tile 指定
	const SDL_Point& get_idx_home() const
	{
		return idx_home;
	}

	// 获取生成点到路径的映射表（键是 special_flag 值，值是 Route）
	const SpawnerRoutePool& get_idx_spawner_pool() const
	{
		return spwaner_route_pool;
	}

	// place_tower: 在 idx_tile 指定的 tile 标记已放置防御塔
	// 注意：此函数仅设置 tile.has_tower 为 true，实际创建 Tower 对象在 TowerManager 中完成
	void place_tower(const SDL_Point& idx_tile)
	{
		tile_map[idx_tile.y][idx_tile.x].has_tower = true;
	}

private:
	// 内部存储的 tile 地图数据：二维数组，第一维为行（y），第二维为列（x）
	TileMap tile_map;
	// 主基地的索引（tile 格子的 x,y）
	SDL_Point idx_home = { 0 };
	// 生成点 id -> Route 的映射缓存（Route 基于 tile_map 生成路径）
	SpawnerRoutePool spwaner_route_pool;

private:
	// trim_str: 去除字符串头尾的空白字符（空格和制表符），返回一个已去除空白的字符串副本
	// 用途：清洗从文件中读取到的行或单元字符串，避免空格导致解析失败
	std::string trim_str(const std::string& str)
	{
		size_t begin_idx = str.find_first_not_of(" \t");
		if (begin_idx == std::string::npos)
			return ""; // 如果整行都是空白，返回空字符串
		size_t end_idx = str.find_last_not_of(" \t");
		size_t idx_range = end_idx - begin_idx + 1;

		return str.substr(begin_idx, idx_range);
	}

	// load_tile_from_string: 将单个 tile 的字符串表示解析为 Tile 对象
	// 字符串格式约定（由 level/map 编辑器或 CSV 决定）：
	//  格式示例： "terrian\decoration\direction\special_flag"
	//  各字段解释：
	//   - terrian: 地形编号（用于从 tileset 中选取地形贴图），若不存在或 <0 则使用默认0
	//   - decoration: 装饰编号（例如桌子、草丫），若不存在则 -1 表示无装饰
	//   - direction: 方向信息（Tile::Direction 枚举），若不存在或 <0 则为默认 0
	//   - special_flag: 特殊标记：0 代表主基地(home)，其他正整数代表生成点 id（用于 spawn 路径）
	//
	// 解析策略：
	//  - 先用 trim_str 清理传入的字符串，然后用 '\\' 分隔，各段转为整数（stoi），
	//    如果某段无法解析为整数（抛出 invalid_argument），则该段设为 -1（表示空或默认）。
	//  - 根据 values 长度依次赋值到 Tile 的字段，超出长度的字段用默认值处理。
	void load_tile_from_string(Tile& tile, const std::string& str)
	{
		std::string str_tidy = trim_str(str);

		std::string str_value;
		std::vector<int> values;
		std::stringstream str_stream(str_tidy);

		// 以反斜杠 '\\' 分隔字段
		while (std::getline(str_stream, str_value, '\\'))
		{
			int value;
			try
			{
				value = std::stoi(str_value);
			}
			catch (const std::invalid_argument&)
			{
				// 无法转换为整数时，使用 -1 作为占位，表示该字段未指定
				value = -1;
			}
			values.push_back(value);
		}

		// 下面根据解析结果给 Tile 字段赋值，缺少字段时使用默认值
		tile.terrian = (values.size() < 1 || values[0] < 0) ? 0 : values[0];
		tile.decoration = (values.size() < 2) ? -1 : values[1];
		// direction 字段需要转换为 Tile::Direction 枚举类型，若未指定则使用 默认0
		tile.direction = (Tile::Direction)((values.size() < 3 || values[2] < 0) ? 0 : values[2]);
		// special_flag: 用于标记特殊功能，例如 0 -> home, >0 -> spawn id
		tile.special_flag = (values.size() <= 3) ? -1 : values[3];
	}

	// generate_map_cache: 遍历已加载的 tile_map，查找特殊标记并构建运行时缓存
	// 具体操作：
	//  - 如果 tile.special_flag < 0，表示该 tile 无特殊用途，跳过
	//  - 如果 tile.special_flag == 0，表示该 tile 是主基地（home），将 idx_home 设置为 tile 的索引
	//  - 如果 tile.special_flag > 0，表示该 tile 是生成点（spawner），使用 Route(tile_map, {x,y})
	//    生成从该 spawner 到主基地的路径并存入 spwaner_route_pool（key 为 special_flag）
	//
	// 说明：Route 的构造函数会基于 tile_map 计算一条合理路径，具体寻路实现见 route.h/route.cpp。
	void generate_map_cache()
	{
		for (int y = 0; y < get_height(); y++)
		{
			for (int x = 0; x < get_width(); x++)
			{
				const Tile& tile = tile_map[y][x];
				if (tile.special_flag < 0)
					continue; // 无特殊标记，跳过

				if (tile.special_flag == 0)
				{
					// special_flag == 0 表示主基地 home
					idx_home.x = x;
					idx_home.y = y;
				}
				else
				{
					// 大于 0 的 special_flag 表示这是一个敌人生成点（Spawner），为其生成 Route 并缓存
					spwaner_route_pool[tile.special_flag] = Route(tile_map, { x, y });
				}
			}
		}
	}

};


#endif // !_MAP_H_
