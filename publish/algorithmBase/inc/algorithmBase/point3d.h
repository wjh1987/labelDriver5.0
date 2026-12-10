#ifndef POINT_3D_H
#define POINT_3D_H
#include "point2d.h"
#include "matrix4x4.h"

namespace ld {
	//rt矩阵的大小
#define RT_MAT_SIZE		16

	class Point3D
	{
	public:
		Point3D();
		Point3D(const Point2D& other);
		Point3D(const Point3D& other);
		Point3D(double dx, double dy, double dz);
		Point3D(const double datas[3]);

		/**
		 *		设置坐标
		 */
		void setPoint(double dx, double dy, double dz);
		void setX(double x);
		void setY(double y);
		void setZ(double z);

		/**
		*		模
		*/
		double mold() const;
		double norm() const;
		double sqrMagnitude() const;

		/**
		*		距离
		*/
		double distance(const Point3D& other) const;
		double distance(double xx, double yy, double zz) const;

		/**
		 *		计算当前点的角度
		 *@return 返回值的范围是[0,2π]
		 *			从(1,0,0)向量到逆时针到当前向量的夹角
		 */
		double radian() const;
		double angle() const;
		double angle180() const;

		/**
		*		计算角度
		*		当前点为中心点C(0,0)，计算∠ACB
		*	@ptA	点A
		*	@ptB	点B
		*	@return		返回以当前点为中心，从A点到B点拟时针方向经过的弧度
		*				[0,2π]
		*				0向量与任意向量的夹角为0度
		*/
		double radian(const Point3D& ptA, const Point3D& ptB) const;
		double angle(const Point3D& ptA, const Point3D& ptB) const;
		double radianSafe(const Point3D& ptA, const Point3D& ptB) const;
		double angleSafe(const Point3D& ptA, const Point3D& ptB) const;
		double angle180(const Point3D& ptA, const Point3D& ptB) const;

		/**
		 *		计算两个向量形成的角度(返回角度)
		 *@return 返回角度
		 *			如果是与零向量计算夹角，则返回0度
		 */
		double radian(const Point3D& other) const;
		double angle(const Point3D& other) const;
		double radianSafe(const Point3D& other) const;
		double angleSafe(const Point3D& other) const;
		double angle180(const Point3D& other) const;
		double angle180(double x, double y, double z) const;

		/**
		*		叉乘
		//y1z2-y2z1)i-(x1z2-x2z1)j+(x1y2-x2y1)k
		*/
		Point3D cross(const Point3D& other) const;

		/**
		 *		点乘(内积)
		 */
		double dot(const Point3D& pt) const;

		/**
		*		单位化
		**/
		bool normalize();
		ld::Point3D normalize() const;

		/**
		 *		旋转平移转换
		 *@rt		旋转平移矩阵，列向量表示
		 *			[	R11   R12  R13  T1
		 *				R21   R22  R23  T2
		 *				R31   R32  R33  T3
		 *				0     0    0    1 ]
		 * pt = pose*pt;
		 * RT*Point = [4*4]*[4*1]
		 */
		void transform(const double rt[RT_MAT_SIZE]);
		void transform(const ld::Matrix4x4& pose);

		/**
		*		旋转(只做旋转)
		*@rt	参考transform中的rt入参
		*/
		void rotate(const double rt[RT_MAT_SIZE]);
		void rotate(const ld::Matrix4x4& pose);

		/**
		 *		平移
		 */
		void translation(const ld::Point3D& offset);

		/**
		 *		获取一个垂直的向量
		 */
		ld::Point3D perpendicular() const ;

		/**
		 *		判断是否为零点
		 */
		bool isZeroPoint() const;

		/**
		 *		判断是否在指定的矩形内
		 */
		bool isInRect(const Point3D& leftTop, const Point3D& rightBottom);

		/**
		 *		判断两个向量是否平行parallel
		 */
		bool isParallel(const Point3D& vector);

		//重载负号
		Point3D operator-() const;

		Point3D operator -(const Point3D& other) const;
		Point3D operator +(const Point3D& other) const;
		Point3D operator -(double offset) const;
		Point3D operator +(double offset) const;
		double operator* (const Point3D& other) const;
		Point3D operator* (double multiplier) const;
		Point3D operator /(double denominator) const;

		void operator+= (const Point3D& other);
		void operator-= (const Point3D& other);
		void operator+= (double offset);
		void operator-= (double offset);

		void operator*= (int multiplier);
		void operator*= (double multiplier);
		void operator/= (double divisor);
		Point3D& operator=(const Point3D& other);
		Point3D& operator=(const Point2D& other);
		bool operator==(const Point3D& other) const;
		

		/**
		 *		获取存储坐标的连续内存
		 */
		const double* datas() const;
		double* datas();

		union
		{
			double xyz[3];
			struct
			{
				double x;
				double y;
				double z;
			};
		};
		
	};

	/**
	 *		获取重心
	 */
	ld::Point3D getGravityCenter(const std::vector<Point3D>& points);

	void getAabbBox(const std::vector<Point3D>& points, OUT Point3D& leftTop, OUT Point3D& rightBottom);
}

// 重载 << 运算符
std::ostream& operator<<(std::ostream& os, const ld::Point3D& pt);

//ld::Point3D operator*()

namespace std {
	template<>
	struct hash<ld::Point3D> {
		size_t operator()(const ld::Point3D& p) const {
			// 组合哈希，不要简单直接^，容易大量冲突
			size_t h1 = std::hash<int>{}(p.x * 100000);
			size_t h2 = std::hash<int>{}(p.y * 100000);
			size_t h3 = std::hash<int>{}(p.z * 100000);
			// 哈希组合算法，移位混合，降低冲突概率
			return h1 ^ (h2 << 3) ^ (h3 << 5);
		}
	};
}

#endif
