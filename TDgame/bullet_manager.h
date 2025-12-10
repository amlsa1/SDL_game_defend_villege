#ifndef _BULLET_MANAGER_H_
#define _BULLET_MANAGER_H_

#include "bullet.h"
#include "manager.h"
#include "arrow_bullet.h"
#include "axe_bullet.h"
#include "shell_bullet.h"
#include "bullet_type.h"

#include <vector>

// BulletManager：管理所有子弹的单例类
// 说明：
// - 这是一个单例（通过继承 Manager<BulletManager> 实现），负责创建、更新、渲染和销毁场上的子弹对象。
// - 所有子弹通过 new 分配，BulletManager 负责在适当的时候 delete 它们 —— 所以它拥有子弹对象的生命周期。
// - 每帧调用 on_update() 会让每个子弹更新自身状态（例如位置、碰撞检测），并且清理那些标记为可移除的子弹。
// - on_render() 负责按顺序绘制子弹。
// - fire_bullet() 是外部调用的接口，用来根据 BulletType 创建对应的子弹并初始化位置/速度/伤害，然后加入管理列表。
class BulletManager : public Manager<BulletManager>
{
	// 由于 Manager 是模板基类，并且 instance() 是静态的，这里把 Manager 声明为友元，
	// 以允许基类访问子类的保护/私有构造函数（单例需要这样做以防外部直接构造）。
	friend class Manager<BulletManager>;

public:
	// 简单类型别名，方便外部引用子弹列表类型
	typedef std::vector<Bullet*> BulletList;

public:
	// 每帧更新：逐个更新子弹并移除已经死亡/到达目的的子弹
	void on_update(double delta)
	{
		// 先让所有子弹执行自己的更新逻辑（例如位置 += 速度 * delta，检查碰撞等）
		for (Bullet* bullet : bullet_list)
			bullet->on_update(delta);

		// 接着用 erase-remove_if 模式清理需要删除的子弹
		// 细节说明（非常重要）：
		// - remove_if 会把满足条件的元素移到容器末尾，返回新的结束迭代器。
		// - erase 会真正从容器中删除这些元素。
		// - 在 lambda 中我们先查询 bullet->can_remove()，如果为 true，说明这个子弹应该被移除：
		//     我们在这里负责 delete 该子弹指针（释放内存），然后返回 true 表示需要从列表中移除该元素。
		// - 也就是说，BulletManager 在这里既检测需要删除的子弹，又负责释放它们的内存。外部不应重复 delete。
		bullet_list.erase(std::remove_if(
			bullet_list.begin(), bullet_list.end(),
			[](const Bullet* bullet)
			{
				bool deletable = bullet->can_remove();
				if (deletable) delete bullet; // 释放对象内存
				return deletable; // 返回 true 表示 remove_if 要移除这个元素
			}), bullet_list.end());
	}

	// 渲染所有子弹（按存储顺序逐个调用它们的 on_render）
	void on_render(SDL_Renderer* renderer)
	{
		for (Bullet* bullet : bullet_list)
			bullet->on_render(renderer);
	}

	// 获取对内部子弹列表的引用
	// 注意：外部拿到引用后不要随意改变列表（比如 delete 或 erase），否则会破坏管理器的内存语义。
	BulletList& get_bullet_list()
	{
		return bullet_list;
	}

	// 创建并发射一个子弹：外部通过这个接口来请求新子弹（例如塔调用）
	// 参数：type - 子弹类型枚举；position - 起始位置；velocity - 速度向量（像素/秒）；damage - 伤害值
	void fire_bullet(BulletType type, const Vector2& position, const Vector2& velocity, double damage)
	{
		Bullet* bullet = nullptr;

		// 根据类型创建具体的 Bullet 子类实例
		switch (type)
		{
		case Arrow:
			bullet = new ArrowBullet();
			break;
		case Axe:
			bullet = new AxeBullet();
			break;
		case Shell:
			bullet = new ShellBullet();
			break;
		default:
			// 出于容错，任何未知类型都退化为 Arrow
			bullet = new ArrowBullet();
			break;
		}

		// 初始化新建子弹的状态（位置、速度、伤害）
		bullet->set_position(position);
		bullet->set_velocity(velocity);
		bullet->set_damage(damage);

		// 把子弹加入管理列表，由 BulletManager 负责后续的更新、渲染和销毁
		bullet_list.push_back(bullet);
	}

protected:
	// 构造函数保护，禁止外部直接构造，单例通过 Manager::instance() 创建
	BulletManager() = default;

	// 析构函数负责清理所有尚在列表中的子弹（如果程序在运行结束前销毁单例）
	~BulletManager()
	{
		// 遍历列表并 delete 每一个子弹指针，防止内存泄漏
		for (Bullet* bullet : bullet_list)
			delete bullet;
	}

private:
	BulletList bullet_list; // 内部保存的子弹指针列表（拥有语义：管理器负责 delete）

};

#endif // !_BULLET_MANAGER_H_
