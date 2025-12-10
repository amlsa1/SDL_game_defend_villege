#ifndef _VECTOR2_H_
#define _VECTOR2_H_

#include <cmath>

// Vector2: 二维向量工具类
// 这个类用于表示二维空间中的向量/点（以 double 精度），并提供常用的向量运算。
// 在游戏中常用于表示位置、速度、尺寸、方向等。
// 设计原则：简单、直观，方便在游戏循环中进行位置与速度计算。
class Vector2
{
public:
	// 成员变量：向量的 x 和 y 分量（以像素或世界坐标为单位，取决于调用方语义）
	double x = 0;
	double y = 0;

public:
	Vector2() = default; // 默认构造（0,0）
	~Vector2() = default;

	// 构造函数：通过 x,y 值构造向量
	Vector2(double x, double y)
		: x(x), y(y) {
	}

	// 运算符重载：向量相加（返回新向量）
	Vector2 operator+(const Vector2& vec) const
	{
		return Vector2(x + vec.x, y + vec.y);
	}

	// 复合赋值加：this += vec（直接在当前向量上累加）
	void operator+=(const Vector2& vec)
	{
		x += vec.x, y += vec.y;
	}

	// 向量相减（返回新向量）
	Vector2 operator-(const Vector2& vec) const
	{
		return Vector2(x - vec.x, y - vec.y);
	}

	// 复合赋值减：this -= vec
	void operator-=(const Vector2& vec)
	{
		x -= vec.x, y -= vec.y;
	}

	// 点积（内积）：返回标量 x1*x2 + y1*y2
	// 用途：计算向量投影、判断夹角余弦、求向量长度平方等
	double operator*(const Vector2& vec) const
	{
		return x * vec.x + y * vec.y;
	}

	// 标量乘法：向量 * 值（返回新向量）
	Vector2 operator*(double val) const
	{
		return Vector2(x * val, y * val);
	}

	// 复合标量乘：this *= val
	void operator*=(double val)
	{
		x *= val, y *= val;
	}

	// 等于比较：两分量同时相等时返回 true
	// 注意：这是精确比较（double），如果需要容差比较请使用 approx_zero 或自行实现
	bool operator==(const Vector2& vec) const
	{
		return x == vec.x && y == vec.y;
	}

	// 比较运算（按长度比较）：用于按向量长度排序等场景
	bool operator>(const Vector2& vec) const
	{
		return length() > vec.length();
	}

	bool operator<(const Vector2& vec) const
	{
		return length() < vec.length();
	}

	// length(): 返回向量的欧几里得长度（sqrt(x^2 + y^2)）
	double length() const
	{
		return sqrt(x * x + y * y);
	}

	// normalize(): 返回单位向量（方向相同，长度为1）
	// 如果原向量长度为 0，则返回 (0,0) 避免除以 0
	Vector2 normalize() const
	{
		double len = length();

		if (len == 0)
			return Vector2(0, 0);

		return Vector2(x / len, y / len);
	}

	// approx_zero(): 判断向量长度是否接近 0（使用阈值 0.0001）
	// 用于避免浮点精度问题，例如判断速度是否为 0
	bool approx_zero() const
	{
		return length() < 0.0001;
	}

};


#endif // !_VECTOR2_H_
#pragma once
