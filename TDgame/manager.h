#ifndef _MANAGER_H_
#define _MANAGER_H_

// 通用单例管理器模板（Manager<T>)
// 说明：
// 这个模板实现了一个非常简单的单例（singleton）获取方式：
// - 对于任何类型 T，你都可以通过 Manager<T>::instance() 得到该类型的全局唯一实例指针。
// - 第一次调用 instance() 时会使用 new 创建一个 T 的实例，并把指针保存在静态成员 manager 中。
// - 后续的调用会直接返回同一个指针（不会再次分配）。
// - 管理器把构造函数设为 protected，析构函数也是 protected，因此外部不能直接删除或栈上创建 Manager<T>。
// 适用场景：
// - 想快速为某个类提供一个全局、单例的访问点时可以用这个模板（例如资源管理器、音频管理器等）。
// 注意与限制（非常重要，务必了解）：
// 1) 该实现不是线程安全的：如果多个线程同时首次调用 instance()，可能会发生竞争（重复 new 或者部分构造）。
//    如果项目是多线程的，请在外部添加同步（例如 std::call_once / mutex）或改用线程安全的单例实现。
// 2) 该实现不会自动 delete 分配的单例对象（没有配套的释放机制）。
//    因此程序退出时这块内存会作为“ intentional leak ”存在，通常操作系统会回收进程内存。
//    如果你需要在程序运行时显式销毁单例，需要自行提供一个释放函数并在合适时机调用。
// 3) 该实现禁用了拷贝构造和赋值操作，防止意外复制单例实例（这点是正确且推荐的）。
// 4) Manager<T> 作为基类的设计假定 T 是可默认构造的（Manager::instance() 使用 new T()），
//    如果你的 T 没有默认构造函数，或需要复杂参数初始化，这个模板就不适用了。


template<typename T>
class Manager
{
public:

	// 获取单例指针：
	// - 如果单例不存在（manager == nullptr），就创建一个 new T()
	// - 返回保存的指针（不会返回引用，为了与项目中现有代码兼容）
	static T* instance()
	{
		if (!manager)
		{
			manager = new T(); // 第一次调用时分配对象
		}
		return manager;
	}

	
private:
	// 静态成员变量，用来保存单例指针。
	// 注意：这里声明了静态指针，实际的定义在文件末尾（模板实例化时会生成具体的静态成员）。
	static T* manager;

protected:
	// 析构函数受保护：
	// - 防止外部直接 delete Manager<T> 类型（只能通过子类或友元来析构）
	// - 注意：模板并没有提供 delete manager 的语义（即没有自动销毁单例）
	~Manager() = default;

	// 构造函数受保护：
	// - 这样可以防止外部直接构造 Manager<T> 对象，强制通过 instance() 访问单例
	Manager() = default;

	// 禁用拷贝构造和赋值运算符，防止意外复制单例类型
	Manager(const Manager&) = delete;

	Manager& operator=(const Manager&) = delete;
	
};

// 静态成员在此处进行模板级别的定义并初始化为 nullptr
// 解释：对于每一个被使用的 T，编译器会在实例化模板时生成一个单独的 manager 静态变量，
// 并在这里把初始值设为 nullptr，保证第一次调用 instance() 时能正确判断需要 new。

template<typename T>
T* Manager<T> ::manager = nullptr;
#endif // !_MANAGER_H_

