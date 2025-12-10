#ifndef _ANIMATION_H_
#define _ANIMATION_H_

#include "timer.h" // 根据时间判断帧（定时器，用于控制动画帧切换）

#include <SDL.h>
#include <vector>
#include <functional>

// Animation 类用于播放基于精灵表（sprite sheet）的逐帧动画。
// - 使用一个 Timer 来按固定时间间隔推进动画帧。
// - 支持循环播放或播放一次后停在最后一帧并触发回调。
class Animation
{
public:
	// 回调类型：动画播放完成时调用（仅当非循环播放时触发）
	typedef std::function<void()> PlayCallback;  

public:
	Animation()
	{
		// 默认构造：定时器非一次性（周期触发），并设置到期行为
		// set_one_shot(false): 定时器会重复触发，以推进帧动画
		timer.set_one_shot(false);  // 每一帧间隔？时间推进一次，不断触发

		// 当定时器触发（间隔到达）时要执行的操作：推进当前帧索引
		// 使用 lambda 捕获 this 的上下文（引用捕获）来修改成员变量
		timer.set_on_timeout(
			[&]()// 每次定时器到达间隔，要累加 frame 的值
			{
				idx_frame++; // 切换到下一帧
				// 如果超出帧总数：根据是否循环来处理
				if (idx_frame >= rect_src_list.size())
				{
					// 当循环播放时，回到第0帧；否则停在最后一帧
					idx_frame = is_loop ? 0 : rect_src_list.size() - 1;
					// 如果不是循环播放且设置了结束回调，则执行回调
					if (!is_loop && on_finished)
						on_finished();
				}
			}
		);
	}

	~Animation() = default;

	// reset(): 重置动画到初始状态
	// - 重启定时器计时（从 0 开始计时）
	// - 将当前帧索引设为 0（显示第一帧）
	void reset()
	{
		timer.restart();

		idx_frame = 0;
	}

	// set_frame_data(): 配置动画所使用的精灵表与帧序列
	// 参数说明：
	// - SDL_Texture* texture: 精灵贴图（整张图包含多帧）
	// - int num_h: 每行帧数（水平帧数）
	// - int num_v: 每列帧数（垂直帧数）
	// - const std::vector<int>& idx_list: 按播放顺序的帧索引列表（索引从0开始，按行优先）
	// 示例：若 num_h=4,num_v=8，则索引 5 表示第 2 列第 2 行的帧（从0计）
	void set_frame_data(SDL_Texture* texture, int num_h, int num_v, const std::vector<int>& idx_list)
	{

		int width_tex, height_tex;

		this->texture = texture; // 保存贴图指针（注意：Animation 不拥有纹理的生命周期）
		SDL_QueryTexture(texture, nullptr, nullptr, &width_tex, &height_tex);
		// 计算每帧的像素宽高（整张贴图被 num_h x num_v 划分）
		width_frame = width_tex / num_h, height_frame = height_tex / num_v;

		// 根据给定的索引列表构造每帧的源矩形（纹理坐标）
		rect_src_list.resize(idx_list.size());
		for (size_t i = 0; i < idx_list.size(); i++)
		{
			int idx = idx_list[i];
			SDL_Rect& rect_src = rect_src_list[i];

			// 通过索引计算所在的列和行，进而计算 x,y
			rect_src.x = (idx % num_h) * width_frame;
			rect_src.y = (idx / num_h) * height_frame;
			rect_src.w = width_frame, rect_src.h = height_frame;
		}
	}

	// set_loop(): 是否循环播放
	// - true: 播放到末尾后回到第 0 帧
	// - false: 播放到末尾后停在最后一帧并触发 on_finished 回调（若设置）
	void set_loop(bool is_loop)
	{
		this->is_loop = is_loop;
	}

	// set_interval(): 设置每帧切换的时间间隔（秒）
	// 这是传递给内部 Timer 的等待时间
	void set_interval(double interval)
	{
		timer.set_wait_time(interval);
	}

	// set_on_finished(): 注册非循环动画播放完毕时的回调
	// 回调会在动画到达末尾（且 is_loop==false）时触发一次
	void set_on_finished(PlayCallback on_finished)
	{
		this->on_finished = on_finished;
	}

	// on_update(): 在主循环中定期调用，传入帧间时间 delta（秒）
	// - 内部会驱动 Timer，Timer 到期后会推进帧索引
	void on_update(double delta)
	{
		timer.on_update(delta);
	}

	// on_render(): 将当前帧绘制到目标渲染器上
	// 参数：
	// - SDL_Renderer* renderer: 渲染目标
	// - const SDL_Point& pos_dst: 目标绘制位置（左上角）
	// - double angle: 绘制时的旋转角度（默认为 0）
	// 注意：此函数会使用 rect_src_list[idx_frame] 作为源矩形
	void on_render(SDL_Renderer* renderer, const SDL_Point& pos_dst, double angle = 0) const
	{
		static SDL_Rect rect_dst;

		rect_dst.x = pos_dst.x, rect_dst.y = pos_dst.y;
		rect_dst.w = width_frame, rect_dst.h = height_frame;

		// SDL_RenderCopyEx 用于支持旋转绘制，最后一个参数指定翻转方式
		SDL_RenderCopyEx(renderer, texture, &rect_src_list[idx_frame], &rect_dst, angle, nullptr, SDL_RendererFlip::SDL_FLIP_NONE);
	}

private:
	Timer timer;                 // 控制帧率的定时器（秒为单位）
	bool is_loop = true;         // 是否循环播放
	size_t idx_frame = 0;        // 当前帧在 rect_src_list 中的索引
	PlayCallback on_finished;    // 非循环时播放完毕的回调函数
	SDL_Texture* texture = nullptr;  // 精灵表纹理指针（不拥有纹理）
	std::vector<SDL_Rect> rect_src_list;  // 每帧对应的源矩形（在纹理上的位置）
	int width_frame = 0, height_frame = 0;  // 每帧的像素宽度和高度

};


#endif // !_ANIMATION_H_
