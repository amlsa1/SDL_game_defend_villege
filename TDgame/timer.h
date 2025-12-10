#ifndef _TIMER_H_
#define _TIMER_H_

#include <functional>
#include <algorithm>

// Timer: 简单的定时器工具类
// 说明：
// - 本定时器以秒为单位记录经过的时间，并在累计时间达到预设的等待时间（wait_time）时触发一次回调（on_timeout）。
// - 支持两种工作模式：
//     1) 周期模式（one_shot == false）：当触发回调后，会继续以相同的间隔重复触发（相当于周期性定时器）。
//     2) 一次性模式（one_shot == true）：当触发回调后只允许触发一次（后续再到达等待时间不再触发）。
// - 提供暂停/恢复功能、重置（restart）功能，以及查询剩余时间的接口。
// - 设计上对精度要求不高，适合游戏中的非精确定时任务（例如延迟事件、技能冷却、波次间隔等）。

class Timer
{
public:
	Timer() = default;
	~Timer() = default;

	// restart(): 重置计时器到初始状态
	// - 将已过去的时间（pass_time）归零
	// - 清除已触发标记（shotted = false），使得 one_shot 模式下可以再次触发（如果再次 restart）
	// - 取消暂停状态（paused = false）
	// 用途：当需要重复使用同一个 Timer 时，调用 restart() 重新开始计时
	void restart() // 重置计时状态
	{
		pass_time = 0;
		shotted = false;
		paused = false;
	}

	// set_wait_time(double val): 设置等待时间（秒）
	// - 当 pass_time 累积到 wait_time 时会触发回调（如果设置了回调）
	// - 如果 wait_time <= 0，将不会触发（get_remaining 会返回 0）
	void set_wait_time(double val)
	{
		wait_time = val;
	}

	// set_one_shot(bool flag): 设置是否为一次性触发
	// - true: 触发一次后（on_timeout 被调用并且 shotted 置为 true）将不再触发，除非调用 restart()
	// - false: 每当累计时间到达或超过 wait_time 时都会触发（并且会把 pass_time 减去 wait_time 继续计时）
	void set_one_shot(bool flag)
	{
		one_shot = flag;
	}

	// set_on_timeout(std::function<void()> on_timeout): 注册回调
	// - on_timeout: 当计时到达 wait_time 时会调用的函数（可为空）
	// - 回调在 Timer 的 on_update 中被直接调用，请确保回调函数内部不会阻塞太久
	void set_on_timeout(std::function<void()> on_timeout)
	{
		this->on_timeout = on_timeout;
	}

	// pause(): 暂停计时
	// - 暂停后调用 on_update 将不会增加 pass_time，也不会触发回调
	void pause()
	{
		paused = true;
	}

	// resume(): 恢复计时
	void resume()
	{
		paused = false;
	}

	// on_update(double delta): 推进计时器（在游戏主循环中每帧调用）
	// 参数：
	// - delta: 上一帧到当前帧的时间间隔（秒），通常由外部传入（例如 1/60）
	// 行为：
	//  1) 如果 paused，则直接返回，不做任何处理。
	//  2) 将 delta 累加到 pass_time。若 pass_time >= wait_time 且 wait_time > 0，则尝试触发回调：
	//       - 对于 one_shot 为 true 的计时器，如果之前已触发过（shotted==true），则不会再次触发。
	//       - 设置 shotted = true 表示已触发（用于 one_shot 模式）。
	//       - 若允许触发且 on_timeout 非空，则调用 on_timeout。
	//       - 触发后从 pass_time 中减去 wait_time（支持周期触发时保留溢出时间）。
	// 注意：
	// - 如果 wait_time 为 0 或负数，则不会触发（get_remaining 返回 0）。
	// - 触发回调后直接在 on_update 内调用回调，回调执行时间应短以免阻塞游戏循环。
	void on_update(double delta)
	{
		if (paused) return;

		pass_time += delta;
		if (pass_time >= wait_time && wait_time > 0.0)
		{
			bool can_shot = (!one_shot || (one_shot && !shotted));
			shotted = true;
			if (can_shot && on_timeout)
				on_timeout();

			// 保留溢出的时间而不是将 pass_time 置零，这样周期性计时器不会积累误差
			pass_time -= wait_time;
		}
	}

	// get_remaining(): 获取距离下一次触发还剩余的时间（秒）
	// - 如果 wait_time <= 0，返回 0（表示没有定时或无效）
	// - 返回非负值
	double get_remaining() const
	{
		if (wait_time <= 0.0) return 0.0;
		return std::max(0.0, wait_time - pass_time);
	}

	// get_wait_time(): 返回当前设置的等待时间（秒）
	double get_wait_time() const { return wait_time; }
	// is_paused(): 返回计时器是否被暂停
	bool is_paused() const { return paused; }

private:
	// pass_time: 已经过去的累计时间（秒），在 on_update 中增加
	double pass_time = 0;
	// wait_time: 目标等待时间（秒），当 pass_time >= wait_time 时触发回调
	double wait_time = 0;
	// paused: 是否暂停
	bool paused = false;
	// shotted: 对于 one_shot 模式，标记是否已经触发过一次，避免再次触发
	bool shotted = false;
	// one_shot: 是否为一次性触发
	bool one_shot = false;
	// on_timeout: 到时回调函数（可为空）
	std::function<void()> on_timeout;
};

#endif // !_TIMER_H_
