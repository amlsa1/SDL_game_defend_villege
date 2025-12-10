#ifndef _COIN_MANAGER_H_
#define _COIN_MANAGER_H_

#include "coin_prop.h"
#include "manager.h"
#include "config_manager.h"

#include <vector>

// CoinManager：管理游戏中的金币数和掉落的金币实体（CoinProp）的单例类
// 口语化详细说明：
// - 这是一个单例（通过继承 Manager<CoinManager> 实现）。
// - 它保存玩家当前的金币数量（num_coin），并负责管理场上出现的金币道具（CoinProp 对象），
//   包括创建、更新、渲染以及销毁这些 CoinProp。
// - 也就是说：CoinManager 既负责数值（当前金币数），也负责物件（掉落金币实体）的生命周期。
// - 外部系统（例如敌人死亡或者关卡奖励）可以通过 CoinManager::instance()->increase_coin() 增加金币，
//   或者通过 spawn_coin_prop() 在地图上生成可交互的金币道具。
class CoinManager : public Manager<CoinManager>
{
	friend class Manager<CoinManager>; // 允许基类访问受保护的构造函数（用于单例创建）

public:
	typedef std::vector<CoinProp*> CoinPropList; // 简单类型别名，便于使用

public:
	// 增加金币数（立即改变数值）
	// 参数 val 可以是小数（double），但通常游戏币会取整。
	void increase_coin(double val)
	{
		num_coin += val; // 直接累加
	}

	// 减少金币数（立即改变数值），并保证不会降到负数
	void decrease_coin(double val)
	{
		num_coin -= val; // 扣除

		// 下限保护：金币不能小于 0
		if (num_coin < 0)
			num_coin = 0;
	}

	// 每帧更新：更新每个 CoinProp（例如漂浮、动画、被拾取等），并清理已标记为可移除的道具
	void on_update(double delta)
	{
		// 先把所有的 CoinProp 更新一次，让它们自己处理位置或拾取逻辑
		for (CoinProp* coin_prop : coin_prop_list)
			coin_prop->on_update(delta);

		// 然后清理那些 can_remove() 返回 true 的 CoinProp。
		// 这里使用 erase-remove_if 模式：
		// - lambda 里检查 coin_prop->can_remove()，如果为 true，表示该道具到期或已被拾取，
		//   我们在这里负责 delete 掉这个对象（释放内存），并返回 true 表示需要从向量中移除元素。
		// - remove_if 会把需删除的元素移到末尾，erase 会把末尾的这些元素从容器中移除。
		// 注意：外部不应该在其他地方删除这些指针，否则会重复 delete。
		coin_prop_list.erase(std::remove_if(coin_prop_list.begin(), coin_prop_list.end(),
			[](CoinProp* coin_prop)
			{
				bool deletable = coin_prop->can_remove();
				if (deletable) delete coin_prop; // 释放对象内存
				return deletable; // 返回 true 表示 remove_if 要移除该元素
			}), coin_prop_list.end());
	}

	// 渲染当前所有的 CoinProp
	// 说明：CoinManager 不自己绘制数值文本，CoinProp 负责自己的渲染（图标、动画等）
	void on_render(SDL_Renderer* renderer)
	{
		for (CoinProp* coin_prop : coin_prop_list)
			coin_prop->on_render(renderer);
	}

	// 获取当前金币数（返回值类型是 double，调用方可以决定是否转换为 int）
	double get_current_coin_num()
	{
		return num_coin;
	}

	// 获取对内部 CoinProp 列表的引用
	// 注意：这是内部容器的直接引用，外部若要遍历可以使用，但不要在外部随意删除或释放其中的指针，
	// 因为 CoinManager 自己负责这些指针的生命周期管理。
	CoinPropList& get_coin_prop_list()
	{
		return coin_prop_list;
	}

	// 在指定位置生成一个掉落的金币道具（可被玩家拾取）
	// 说明：函数会 new 一个 CoinProp、设置位置并把它加入到管理列表。
	// 调用方不需也不应 delete 返回的对象，删除由 CoinManager 负责（在 on_update 或析构时）。
	void spawn_coin_prop(const Vector2& position)
	{
		CoinProp* coin_prop = new CoinProp(); // 分配新的金币道具
		coin_prop->set_position(position); // 设置生成位置（像素坐标）

		coin_prop_list.push_back(coin_prop); // 加入管理列表，由管理器负责后续更新/渲染/销毁
	}

protected:
	// 构造函数被保护，保证只能通过 Manager<CoinManager>::instance() 创建单例
	CoinManager()
	{
		// 从配置中读取初始金币数（ConfigManager 是单例）
		num_coin = ConfigManager::instance()->num_initial_coin;
	}

	// 析构函数会释放所有还存在的 CoinProp，避免内存泄漏（如果单例在程序结束前被销毁）
	~CoinManager()
	{
		for (CoinProp* coin_prop : coin_prop_list)
			delete coin_prop;
	}

private:
	// 当前金币数，double 类型以便支持小数货币（如果不需要可以当作整数使用）
	double num_coin = 0;

	// 内部持有的金币道具列表（拥有语义：CoinManager 负责 delete）
	CoinPropList coin_prop_list;

};


#endif // !_COIN_MANAGER_H_
