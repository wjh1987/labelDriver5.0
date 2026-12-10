#ifndef ELLIPSE_H
#define ELLIPSE_H

#include "ossLib.h"
#include "line.h"

//me = marker extraction
namespace ld {
	class Ellipse
	{
	public :
		Ellipse();
		Ellipse(const ld::Point2D& center,double a,double b,double theta);

		Ellipse(const Ellipse& other);
		~Ellipse();

		/**
		*		调用拟合椭圆方程系数的方法拟合椭圆
		*@points		待拟合的点
		*@pointNum		points的数量
		*@ellipseInfo	返回拟合出来的椭圆信息
		*@return		成果返回 true，否则false
		*/
		bool fitEllipse(const Point2D* points, int pointNum);
		bool fitEllipse(const std::vector<Point2D>& points);

		/*
		*		@brief：根据椭圆的参数方程得到椭圆的一般方程：A·x^2 + B·x·y + C·y^2 + D·x + E·y + F = 0。
		*		@params[in and out]：椭圆一般方程的参数A、B、C、D、E和F。
		*		@return：是否可以计算出椭圆的一般方程
		*/
		bool getGeneralFormulaEquation(double& A, double& B, double& C, double& D, double& E, double& F);

		/**
		*		获取直线与椭圆的两个交点
		*@p1				直线上的点1
		*@p2				直线上的点2
		*@iP1				返回的交点1
		*@iP2				返回的交点2
		*@return		成果返回 true，否则false
		*/
		bool getIntersectionPoints(const Point2D& p1,const Point2D& p2
			, OUT Point2D& iP1, OUT Point2D& iP2);

		bool getIntersectionPoints(const ld::Line& line
			, OUT Point2D& iP1, OUT Point2D& iP2);

		/**
		 *		获取一个点距离椭圆边缘的距离
		 *			当前点与椭圆心连线，连线与椭圆的交点与该点的距离。
		 *@ellipseInfo		椭圆信息
		 *@pt				指定的点
		 *@return			返回椭圆交点与指定点的距离
		 *					失败返回-1(小于0的数)
		 */
		double getPointToEdgeDistance(const ld::Point2D& pt);

		/**
		 *		获取拟合点与椭圆的误差
		 *@ellipseInfo		椭圆信息
		 *@points			用于拟合的边缘点
		 *@pointNum			边缘点个数
		 *@averageError		[返回参数] 返回平均误差
		 *@return			返回最大误差值
		 *					失败返回-1
		 */
		double getFitError(const Point2D* points, int pointNum,OUT double& averageError,OUT ld::Point2D& offset);
		double getFitError(const std::vector<ld::Point2D>& points, OUT double& averageError, OUT ld::Point2D& offset);
		double getFitError(const std::vector<ld::Point2D>& points,OUT std::vector<double>& pointErrors, OUT double& averageError);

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
		
		double a;		//半轴
		double b;		//半轴
		double theta;	//弧度
	};
}

// 重载 << 运算符
std::ostream& operator<<(std::ostream& os, const ld::Ellipse& ellipse);

#endif // ELLIPSEFITTING_H

