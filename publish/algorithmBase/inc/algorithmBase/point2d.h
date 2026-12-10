#ifndef POINT_2D_H
#define POINT_2D_H

#include <vector>
#include <memory>
#include <iostream>
#include "ossDll.h"
#include "algorithmBase/math.h"

namespace ld {


#define RT_MAT_SIZE_2D		9

	class Point2D
	{
	public:
		Point2D();
		Point2D(double xx, double yy);
		Point2D(const Point2D& pt);

		/**
		 *		计算与指定点的距离
		 */
		double distance(double x,double y) const;
		double distance(const Point2D& pt) const;

		/**
		 *		计算当前点的角度
		 *@return 返回值的范围是[0,2π]
		 *			从(1,0)向量到逆时针到当前向量的夹角
		 */
		double radian() const;
		double angle() const;
		double angle180() const;
		double radianSafe() const;
		double angleSafe() const;
		

		/**
		 *		计算与指定向量形成的夹角
		 *@return		返回以当前向量为开始，到pt向量逆时针方向经过的角度
		 *				[0,2π]
		 */
		double radian(const Point2D& ptA) const;
		double angle(const Point2D& ptA) const;
		double angle180(const Point2D& ptA) const;
		double radianSafe(const Point2D& other) const;
		double angleSafe(const Point2D& other) const;

		/**
		 *		计算三个点形成的角度
		 *		当前点为中心点C，计算∠ACB
		 *@ptA	点A
		 *@ptB	点B
		 *@return		返回以当前点为中心，从A点到B点逆时针方向经过的弧度
		 *				[0,2π]
		 */
		double radian(const Point2D& ptA, const Point2D& ptB) const;
		double angle(const Point2D& ptA, const Point2D& ptB) const;
		double angle180(const Point2D& ptA, const Point2D& ptB) const;
		double radianSafe(const Point2D& ptA, const Point2D& ptB) const;
		double angleSafe(const Point2D& ptA, const Point2D& ptB) const;

		/**
		*		计算三个点形成的角度
		*		当前点为中心点C，计算角 ACB
		*@xA	点A的X坐标
		*@yA	点A的Y坐标
		*@xB	点B的X坐标
		*@yB	点B的Y坐标
		*@return		返回以当前点为中心，从A点到B点逆时针方向经过的弧度
		*				[0,2π]
		*/
		double radian(double xA, double yA, double xB, double yB) const;
		double angle(double xA, double yA, double xB, double yB) const;
		double angle180(double xA, double yA, double xB, double yB) const;
		double radianSafe(double xA, double yA, double xB, double yB) const;
		double angleSafe(double xA, double yA, double xB, double yB) const;

		/**
		*		模
		*/
		double mold() const;

		/**
		*		叉乘
		*@return 返回叉乘结果x1*y2 - x2*y1
		*/
		double cross(const Point2D& other) const;

		/**
		 *		点乘(内积)
		 *@return	返回点乘结果x1*y1 + x2*y2
		 */
		double dot(const Point2D& pt) const;

		/**
		*		单位化
		**/
		bool normalize();


		/**
		*		获取一个垂直的向量
		*/
		ld::Point2D perpendicular() const;

		/**
		 *		旋转平移转换
		 *@rt		旋转平移矩阵，列向量表示
		 *			[	R11   R12  T1
		 *				R21   R22  T2
		 *				0     0    1 ]
		 */
		void transform(const double rt[RT_MAT_SIZE_2D]);

		/**
		 *		平移
		 */
		void translate(double translateX, double translateY);

		/**
		 *		旋转
		 */
		void rotate(double rotateAngle);

		/**
		 *		平移旋转
		 *@translateX	X平移量
		 *@translateY	Y平移量
		 *@rotateAngle	逆时针旋转量(角度)
		 */
		void translateAndRotate(double translateX, double translateY, double rotateAngle);

		/**
		 *		旋转平移
		 *@rotateAngle	逆时针旋转量(角度)
		 *@translateX	X平移量
		 *@translateY	Y平移量
		 */
		void rotateAndTranslate(double rotateAngle,double translateX, double translateY);

		double getX() const;
		double getY() const;
		void setX(double x);
		void setY(double y);
		void setPoint(double x,double y);

		/**
		 *		角度转弧度to radian
		 */
		static double toRadian(double degrees);

		/**
		 *		弧度转角度
		 */
		static double toDegree(double radian);

		/**
		*		判断是否为零点
		*/
		bool isZeroPoint() const;

		/**
		 *		当前点减去指定点
		 */
		Point2D Minus(const Point2D& other) const;

		/**
		 *		判断是否在指定的矩形框内
		 */
		bool isInRectangular(const Point2D& leftTop, const Point2D& rightBottom) const;
		bool isInRectangular(double left,double top,double right,double bottom) const;

		//重载负号
		Point2D operator-() const;

		Point2D operator-(const Point2D& other) const;
		Point2D operator+(const Point2D& other) const;
		Point2D operator/(double divisor) const;
		double operator* (const Point2D& other) const;
		Point2D operator* (double multiplier) const;

		void operator+= (const Point2D& other);
		void operator-= (const Point2D& other);

		void operator*= (int multiplier);
		void operator*= (double multiplier);
		void operator/= (double divisor);
		Point2D& operator=(const Point2D& other);

		// 重载小于号运算符
		bool operator<(const Point2D& other) const;

		/**
		*		获取存储坐标的连续内存
		*/
		const double* datas() const;

		union
		{
			double xy[2];
			struct
			{
				double x;
				double y;
			};
		};
	};
}

// 重载 << 运算符
std::ostream& operator<<(std::ostream& os, const ld::Point2D& pt);

#endif
