#ifndef CIRCLE__H_
#define CIRCLE__H_

#include "point2d.h"
#include "line.h"

namespace ld
{
	class Circle
	{
	public:
		Circle();
		Circle(const Circle& other);
		~Circle();

		/**
		 *		拟合成圆
		 *@points		待拟合的点
		 *@pointNum		points的数量
		 *@circleInfo	返回拟合出来的圆信息
		 *@return		成果返回 true，否则false
		 */
		bool fitCircle(Point2D* points,int pointNum);

		bool fitCircle(std::vector<Point2D>& points);

		/**
		*		获取直线与圆的两个交点
		*@circleInfo		圆的信息
		*@p1				直线上的点1
		*@p2				直线上的点2
		*@iP1				返回的交点1
		*@iP2				返回的交点2
		*@return		成果返回 true，否则false
		*/
		bool getIntersectionPointOfCircleAndLine(Point2D p1, Point2D p2
			, OUT Point2D& iP1, OUT Point2D& iP2);

		
	public:

		union
		{
			ld::Point2D center;
			struct
			{
				double xc;
				double yc;
			};
		};
		
		double radius;
	};
}

// 重载 << 运算符
std::ostream& operator<<(std::ostream& os, const ld::Circle& circle);

#endif // ELLIPSEFITTING_H
