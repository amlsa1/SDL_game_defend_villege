#ifndef _TILE_H_
#define _TILE_H_

#include <vector>

// 每个地图格子的标准像素大小
// 说明：游戏中所有关于格子大小的计算都应基于这个宏，例如渲染时每个 tile 的像素宽高、
//      放置塔的位置对齐、角色走格子时的速度基准等。
#define SIZE_TILE 48

// Tile: 表示地图上单个格子（tile）的数据结构
// 该结构尽量保持简单，包含渲染所需的索引和游戏逻辑相关的标记字段。
struct Tile
{
	// Direction: 表示在地图编辑器中该格子上记录的方向信息
	// 这个方向通常用于表示从某个生成点沿着每个 tile 的方向一步步走到主基地（见 Route 实现）
	// 注意：Direction::None 表示该格子没有方向信息（不可作为路径的一部分）
	enum class Direction
	{
		None = 0,
		Up,
		Down,
		Left,
		Right
	};

	// 地形编号（用于从 tileset 中挑选渲染图块）
	// - 默认 0 表示默认地形
	int terrian = 0; 
	// 装饰编号（如草、石头、树等），-1 表示无装饰
	int decoration = -1;
	// special_flag：特殊标记，语义由地图格式约定
	// - 一般规则（项目约定）：
	//     0 => 主基地 (home) 的位置
	//     >0 => 生成点 id（spawner id），用于敌人从该点出生并沿 direction 前进
	//     <0 => 无特殊用途
	int special_flag = -1;
	// 标记该格子上是否已经放置了防御塔（放塔后应设置为 true）
	bool has_tower = false;
	// 存储方向信息，缺省为 None
	Direction direction = Direction::None;

};
// TileMap 类型：二维数组（行优先），第一维是 y（行），第二维是 x（列）
// 使用 vector<vector<Tile>> 的原因是简单直观，方便序列化/反序列化与按行读取
typedef std::vector<std::vector<Tile>> TileMap;


#endif // !_TILE_H_
