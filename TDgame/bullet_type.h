#ifndef _BULLET_TYPE_H_
#define _BULLET_TYPE_H_

// 子弹类型枚举：定义了游戏中所有子弹的类型
// 作用：用于统一标识不同种类的子弹，方便在代码中根据类型进行判断和处理
// 例如：创建子弹时根据类型实例化对应类，塔类指定发射的子弹类型等
enum BulletType
{
    Arrow,   // 弓箭子弹：对应项目中的ArrowBullet类，由弓箭手塔(ArcherTower)发射
    Axe,     // 斧头子弹：对应项目中的AxeBullet类，由斧兵塔(AxemanTower)发射
    Shell    // 炮弹子弹：对应项目中的ShellBullet类，由炮手塔(GunnerTower)发射
};

#endif // !_BULLET_TYPE_H_