#ifndef	RECT2_H
#define RECT2_H

#include <vector>
#include <memory>
#include <iostream>
#include <algorithmBase/point2d.h>
#pragma  warning( disable: 4661 )

namespace ld {

	template <typename T>
	class Rect2
	{
	public:
		Rect2();
		Rect2(T left, T top, T right,T bottom);
		Rect2(const Rect2& other);

		/**
		 *		设置矩形
		 */
		void setRect(T left, T top, T width, T height);

		/**
		 *		判断是否包含指定的点
		 */
		bool contains(const ld::Point2D& pt) const;

		T x() const;
		T y() const;
		T width() const;
		T height() const;

		ld::Point2D leftTop() const;
		ld::Point2D rightBottom() const;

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
		void translationAndRotation(T translateX, T translateY, double rotateAngle);

		/**
		 *		旋转平移
		 *@rotateAngle	逆时针旋转量(角度)
		 *@translateX	X平移量
		 *@translateY	Y平移量
		 */
		void rotationAndTranslation(double rotateAngle, T translateX, T translateY);

		/**
		 *		获取中心点
		 */
		ld::Point2D center() const;

		/**
		*		获取存储坐标的连续内存
		*/
		const T* datas() const;

		/**
		 *		计算交集
		 */
		Rect2<T> intersection(T tLeft, T tTop, T tRight, T tBottom) const;
		Rect2<T> intersection(const Rect2<T>& other) const;

		/**
		 *		将矩形摆正(原来有可能left > right 或者 top > bottom)
		 */
		void normalRect();

		union
		{
			T pos[4];
			struct
			{
				T left;
				T top;
				T right;
				T bottom;
			};
		};
	};

	template DLL_EXPORT class Rect2<int>;
	template DLL_EXPORT class Rect2<double>;
	template DLL_EXPORT class Rect2<float>;

	typedef Rect2<int>		Rect2I;
	typedef Rect2<double>	Rect2D;
	typedef Rect2<float>	Rect2F;
}




#endif
