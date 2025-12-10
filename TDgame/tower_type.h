#ifndef _TOWER_TYPE_H_
#define _TOWER_TYPE_H_

// 塔的类型枚举（TowerType）
// 说明：就是把游戏里三种塔列出来，方便代码里用名字而不是魔法数字。
// 注意：如果后续想增加新塔，记得在这里加上枚举值并在 Config/资源中补相应配置。
enum TowerType
{
	Archer, // 弓手塔
	Axeman, // 斧手塔
	Gunner  // 炮手塔
};

#endif // !_TOWER_TYPE_H_
