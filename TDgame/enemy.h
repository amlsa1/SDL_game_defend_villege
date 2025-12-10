#ifndef _ENEMY_H_
#define _ENEMY_H_

#include "timer.h"        // 用于敌人技能、受击闪烁、速度恢复等计时功能
#include "route.h"        // 包含敌人移动路径的相关定义
#include "vector2.h"      // 用于2D坐标计算（位置、速度、方向等）
#include "animation.h"    // 用于敌人动画播放（上下左右移动、受击闪烁等）
#include "config_manager.h"// 用于获取游戏配置数据

#include <functional>     // 提供函数对象，用于定义技能释放的回调函数

// 敌人基类：所有具体敌人类型（如哥布林、史莱姆等）的父类
// 封装了所有敌人共有的属性和行为，包括移动、受击、动画播放、技能触发等
class Enemy
{
public:
    // 技能释放回调函数类型：当敌人释放技能时，通过该回调通知外部（如 EnemyManager）
    // 参数：触发技能的敌人实例指针
    typedef std::function<void(Enemy* enemy)> SkillCallback;

public:
    // 构造函数：初始化敌人的各种计时器和默认状态
    Enemy()
    {
        // 技能计时器：设置为循环触发（非一次性），超时后调用技能释放回调
        timer_skill.set_one_shot(false);
        timer_skill.set_on_timeout([&]() { on_skill_released(this); });

        // 受击闪烁计时器：设置为一次性触发，等待时间0.075秒（控制闪烁时长）
        // 超时后关闭闪烁效果
        timer_sketch.set_one_shot(true);
        timer_sketch.set_wait_time(0.075);
        timer_sketch.set_on_timeout([&]() { is_show_sketch = false; });

        // 速度恢复计时器：设置为一次性触发，超时后将速度恢复为最大速度
        timer_restore_speed.set_one_shot(true);
        timer_restore_speed.set_on_timeout([&]() { speed = max_speed; });
    }

    // 析构函数：默认实现（基类析构函数为虚函数更合理，但此处保持原代码）
    ~Enemy() = default;

    // 每帧更新函数：处理敌人的移动、状态更新、动画切换等逻辑
    // delta：当前帧与上一帧的时间间隔（秒），用于计算移动距离和更新计时器
    void on_update(double delta) //帧更新
    {
        // 更新所有计时器（技能冷却、受击闪烁、速度恢复）
        timer_skill.on_update(delta);
        timer_sketch.on_update(delta);
        timer_restore_speed.on_update(delta);

        // 计算当前帧的移动距离（速度 * 时间）
        Vector2 move_distance = velocity * delta;
        // 计算当前位置到目标点的距离
        Vector2 target_distance = position_target - position;
        // 移动敌人：如果可移动距离小于到目标点的距离，则移动全部可移动距离；否则直接到达目标点
        position += move_distance < target_distance ? move_distance : target_distance;

        // 如果到达目标点（距离接近0）
        if (target_distance.approx_zero())
        {
            idx_target++; // 切换到路径中的下一个目标点索引
            refresh_position_target(); // 更新目标点坐标

            // 重新计算移动方向（从当前位置到新目标点的单位向量）
            direction = (position_target - position).normalize();
        }

        // 根据方向、速度和瓦片大小计算实际速度（瓦片大小用于统一游戏内单位）
        velocity.x = direction.x * speed * SIZE_TILE;
        velocity.y = direction.y * speed * SIZE_TILE;

        // 判断X方向速度是否大于Y方向（用于决定播放水平还是垂直动画）
        bool is_show_x_amin = abs(velocity.x) >= abs(velocity.y);

        // 根据是否受击闪烁，选择对应的动画集（正常动画/闪烁动画）
        if (is_show_sketch)
        {
            if (is_show_x_amin)
                // X方向移动：右移播放右侧闪烁动画，左移播放左侧闪烁动画
                anim_current = velocity.x > 0 ? &anim_right_sketch : &anim_left_sketch;
            else
                // Y方向移动：下移播放下侧闪烁动画，上移播放上侧闪烁动画
                anim_current = velocity.y > 0 ? &anim_down_sketch : &anim_up_sketch;
        }
        else
        {
            if (is_show_x_amin)
                // X方向移动：右移播放右侧正常动画，左移播放左侧正常动画
                anim_current = velocity.x > 0 ? &anim_right : &anim_left;
            else
                // Y方向移动：下移播放下侧正常动画，上移播放上侧正常动画
                anim_current = velocity.y > 0 ? &anim_down : &anim_up;
        }

        // 更新当前动画（推进动画帧）
        anim_current->on_update(delta);
    }

    // 渲染函数：绘制敌人和血条
    // renderer：SDL渲染器，用于绘制图像
    void on_render(SDL_Renderer* renderer)
    {
        static SDL_Rect rect;       // 临时矩形变量，用于绘制血条
        static SDL_Point point;     // 临时点变量，用于指定动画绘制位置
        static const int offset_y = 2; // 血条与敌人之间的垂直偏移量
        static const Vector2 size_hp_bar = { 40, 8 }; // 血条的大小（宽40，高8）
        static const SDL_Color color_border = { 116, 185, 124, 255 }; // 血条边框颜色（绿色系）
        static const SDL_Color color_content = { 226, 255, 194, 255 }; // 血条内容颜色（浅绿）

        // 计算动画绘制的左上角位置（敌人位置减去自身一半大小，使敌人中心与position对齐）
        point.x = (int)(position.x - size.x / 2);
        point.y = (int)(position.y - size.y / 2);

        // 绘制当前动画（根据移动方向和状态选择的动画）
        anim_current->on_render(renderer, point);

        // 如果当前生命值小于最大生命值，绘制血条
        if (hp < max_hp)
        {
            // 绘制血条内容（随生命值变化长度）
            rect.x = (int)(position.x - size_hp_bar.x / 2); // 血条X坐标（居中）
            rect.y = (int)(position.y - size.y / 2 - size_hp_bar.y - offset_y); // 血条Y坐标（敌人上方）
            rect.w = (int)(size_hp_bar.x * (hp / max_hp)); // 血条宽度（按生命值比例计算）
            rect.h = (int)size_hp_bar.y; // 血条高度
            SDL_SetRenderDrawColor(renderer, color_content.r, color_content.g, color_content.b, color_content.a);
            SDL_RenderFillRect(renderer, &rect);

            // 绘制血条边框（固定长度）
            rect.w = (int)size_hp_bar.x; // 恢复血条总宽度
            SDL_SetRenderDrawColor(renderer, color_border.r, color_border.g, color_border.b, color_border.a);
            SDL_RenderDrawRect(renderer, &rect);
        }
    }

    // 设置技能释放的回调函数
    // 当敌人技能计时器超时后，会调用该回调通知外部处理技能效果（如治疗友军）
    void set_on_skill_released(SkillCallback on_skill_released)
    {
        this->on_skill_released = on_skill_released;
    }

    // 增加生命值
    // val：增加的生命值，超过最大生命值时会被截断到最大生命值
    void increase_hp(double val)
    {
        hp += val;

        if (hp > max_hp)
            hp = max_hp;
    }

    // 减少生命值（受击时调用）
    // val：减少的生命值，生命值小于等于0时标记敌人为无效（待删除），并触发受击闪烁
    void decrease_hp(double val)
    {
        hp -= val;

        if (hp <= 0)
        {
            hp = 0;
            is_valid = false; // 生命值为0，标记为无效
        }

        is_show_sketch = true; // 触发受击闪烁效果
        timer_sketch.restart(); // 重启闪烁计时器（刷新闪烁时长）
    }

    // 减速敌人（被技能击中时调用）
    // 暂时将速度降低0.5，1秒后恢复原速度（通过timer_restore_speed控制）
    void slow_down()
    {
        speed = max_speed - 0.5; // 降低速度
        timer_restore_speed.set_wait_time(1); // 设置1秒后恢复
        timer_restore_speed.restart(); // 启动恢复计时器
    }

    // 设置敌人当前位置
    void set_position(const Vector2& position)
    {
        this->position = position;
    }

    // 设置敌人的移动路径，并刷新初始目标点
    // route：路径指针，敌人将沿该路径的点依次移动
    void set_route(const Route* route)
    {
        this->route = route;

        refresh_position_target(); // 初始化第一个目标点
    }

    // 标记敌人为无效（待删除）
    // 通常在敌人到达终点或生命值归零时调用
    void make_invalid()
    {
        is_valid = false;
    }

    // 获取当前生命值
    double get_hp() const
    {
        return hp;
    }

    // 获取敌人碰撞箱大小
    const Vector2& get_size() const
    {
        return size;
    }

    // 获取当前位置
    const Vector2& get_position() const
    {
        return position;
    }

    // 获取当前速度向量
    const Vector2& get_velocity() const
    {
        return velocity;
    }

    // 获取敌人对基地的伤害值
    double get_damage() const
    {
        return damage;
    }

    // 获取敌人死亡时的金币奖励比例（用于计算实际奖励）
    double get_reward_ratio() const
    {
        return reward_ratio;
    }

    // 获取技能治疗范围（基于瓦片大小的实际像素范围）
    double get_recover_radius() const
    {
        return SIZE_TILE * recover_range;
    }

    // 获取技能治疗强度（每次治疗的生命值）
    double get_recover_intensity() const
    {
        return recover_intensity;
    }

    // 判断敌人是否可被删除（无效状态）
    bool can_remove() const
    {
        return !is_valid;
    }

    // 计算敌人在路径上的进度（0~1）
    // 用于判断敌人是否接近基地等逻辑
    double get_route_process() const
    {
        // 如果路径只有一个点，进度为1（已到达）
        if (route->get_idx_list().size() == 1)
            return 1;

        // 进度 = 当前目标点索引 / 路径总点数-1（因为最后一个点是终点）
        return (double)idx_target / (route->get_idx_list().size() - 1);
    }

protected:
    Vector2 size; // 敌人碰撞箱大小（宽和高）

    Timer timer_skill; // 技能计时器：控制技能释放间隔

    // 移动动画（四个方向的正常动画和受击闪烁动画）
    Animation anim_up;          // 上移正常动画
    Animation anim_down;        // 下移正常动画
    Animation anim_left;        // 左移正常动画
    Animation anim_right;       // 右移正常动画
    Animation anim_up_sketch;   // 上移受击闪烁动画
    Animation anim_down_sketch; // 下移受击闪烁动画
    Animation anim_left_sketch; // 左移受击闪烁动画
    Animation anim_right_sketch;// 右移受击闪烁动画

    // 敌人属性（由派生类通过配置初始化）
    double hp = 0;              // 当前生命值
    double max_hp = 0;          // 最大生命值
    double speed = 0;           // 当前移动速度
    double max_speed = 0;       // 最大移动速度（基础速度）
    double damage = 0;          // 对基地的伤害值
    double reward_ratio = 0;    // 死亡时的金币奖励比例
    double recover_interval = 0;// 技能（治疗）间隔时间
    double recover_range = 0;   // 技能（治疗）范围（瓦片单位）
    double recover_intensity = 0;// 技能（治疗）强度（每次治疗量）

private:
    Vector2 position;       // 当前位置（中心点坐标）
    Vector2 velocity;       // 当前速度向量（X和Y方向的移动速度）
    Vector2 direction;      // 移动方向向量（单位向量，指示朝向）

    bool is_valid = true;   // 敌人是否有效（false表示待删除）

    Timer timer_sketch;     // 受击闪烁计时器：控制闪烁效果的持续时间
    bool is_show_sketch = false; // 是否显示受击闪烁动画

    Animation* anim_current = nullptr; // 当前播放的动画指针

    SkillCallback on_skill_released; // 技能释放回调函数（由外部设置）

    Timer timer_restore_speed; // 速度恢复计时器：控制减速效果的持续时间

    const Route* route = nullptr;  // 敌人行进路径（指向路径数据，不负责释放）
    int idx_target = 0;            // 当前目标点在路径中的索引
    Vector2 position_target;       // 当前目标点的坐标（路径中idx_target对应的点）

private:
    // 刷新当前目标点坐标（根据路径的索引列表计算）
    void refresh_position_target()
    {
        const Route::IdxList& idx_list = route->get_idx_list(); // 获取路径中的所有点索引

        // 如果当前目标点索引有效（未超出路径点数量）
        if (idx_target < idx_list.size())
        {
            const SDL_Point& point = idx_list[idx_target]; // 获取路径点的网格索引
            static const SDL_Rect& rect_tile_map = ConfigManager::instance()->rect_tile_map; // 地图的矩形区域（像素坐标）

            // 计算目标点的像素坐标：
            // 地图X坐标 + 网格X索引*瓦片大小 + 瓦片一半大小（使目标点为瓦片中心）
            position_target.x = rect_tile_map.x + point.x * SIZE_TILE + SIZE_TILE / 2;
            position_target.y = rect_tile_map.y + point.y * SIZE_TILE + SIZE_TILE / 2;
        }
    }

};

#endif // !_ENEMY_H_