#ifndef	LINE_H
#define LINE_H

#include "ossLib.h"
#include "point2d.h"
#include "point3d.h"

namespace ld
{
	//直线的点向式方程P = P0 + aN;
	class Line
	{
	public:
		Line();
		Line(const Line& line);

		/**
		 *		通过点向式构建直线
		 * *@bDirection		如果是点向式，则为true,两点式则为false
		 */
		Line(const ld::Point2D& pt, const ld::Point2D& direction, bool bDirection = true);

		/**
		 *		通过点向式构建直线
		 * *@bDirection		如果是点向式，则为true,两点式则为false
		 */
		Line(const ld::Point3D& pt, const ld::Point3D& direction, bool bDirection = true);

		~Line();

		void setLineByDirection(const ld::Point3D& pt, const ld::Point3D& direction);
		void setLineByTwoPoints(const ld::Point3D& pt, const ld::Point3D& direction);

		/**
		 *		获取直线方程(两点式)
		 */
		bool getLineEquation(double x1, double y1, double x2, double y2);
		bool getLineEquation(double x1, double y1, double z1, double x2, double y2, double z2);
		bool getLineEquation(const Point2D& p1, const Point2D& p2);
		bool getLineEquation(const Point3D& p1, const Point3D& p2);

		/**
		*		@brief：输入一组点使用最小二乘法拟合二维直线y = k·x + b。即：kx - y + 0·z + b = 0。
		*		@params：pointsList表示所有代拟合的点。
		*/
		bool fitLine(const std::vector<ld::Point2D>& pointsList);
		bool fitLine(const std::vector<ld::Point3D>& points);

		/**
		 *		通过X坐标获取Y
		 */
		double getY(double x) const;

		/**
		 *		通过Y坐标获取X
		 */
		double getX(double y) const;

		ld::Point3D getPointByX(double x) const;
		ld::Point3D getPointByY(double y) const;
		ld::Point3D getPointByZ(double z) const;

		/**
		 *		获取点到线的距离
		 *@return	返回点到线的距离，带有正负号
		 */
		double getPointToLineDistance(const Point2D& pt)const ;
		double getPointToLineDistance(double x,double y) const;
		double getPointToLineDistance(const Point3D& pt)const;
		double getPointToLineDistance(double x, double y, double z) const;

		/**
		 *		获取两条直线的最短距离
		 */
		double lineLineDistance(const Line& otherLine) const;

		/**
		 *		计算两条直线的交点
		 */
		bool getIntersection(const Line &line,OUT ld::Point2D& intersectionPt) const;

		/**
		 *		获取二维一般式的表达式
		 */
		bool getGeneralFormulaEquation(double &a,double &b,double &c) const;

		/**
		 *		获取与X轴的倾角
		 * @return 返回角度
		 */
		double getXAxisAngle() const;

		/**
		 *		获取直线上的一点A,使得AP垂直于直线(过直线外一点作已知直线的垂线)
		 */
		ld::Point3D getPerpendicularPoint(const ld::Point3D& P) const;
		ld::Point2D getPerpendicularPoint(const ld::Point2D& P) const;

		/**
		 *		判断点M,N是否在直线AB的同一侧
		 */
		static bool IsAtSameSideOfLine(const ld::Point2D& pointM, const ld::Point2D& pointN,
			const ld::Point2D& pointA, const ld::Point2D& pointB);
	public:
		ld::Point3D		m_p0;
		ld::Point3D		m_direction;
	};
}

// 重载 << 运算符
std::ostream& operator<<(std::ostream& os, const ld::Line& line);

#endif // LINE_H
