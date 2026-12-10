#ifndef CUBIC_SPLINE_H
#define CUBIC_SPLINE_H

#include "point2d.h"
#include <vector>

namespace ld
{
	struct CubicCofficience
	{
		double a;  // 常数项
		double b;  // 一次项系数
		double c;  // 二次项系数
		double d;  // 三次项系数
	};

	class CubicSpline
	{
	public:
		CubicSpline();
		~CubicSpline();

		/**
		* @brief：只存在两个点时使用线性插值
		* @params[out]：插值出的直线函数的参数被保存在相应的成员变量中。
		* @params[in]：pointA和pointB为用于插值直线的两个点。
		*/
		bool linearInterpolationFunc(ld::Point2D pointA, ld::Point2D pointB);

		/**
		* @brief：存在两个点时使用抛物线插值
		* @params[out]：插值出的抛物线参数被保存在相应的成员变量中。
		* @params[in]：pointA、pointB和pointC为用于插值抛物线的三个点。
		*/
		bool parabolaInterpolationFunc(ld::Point2D pointA, ld::Point2D pointB, ld::Point2D pointC);

		/**
		* @brief：根据插值数据点求解每一个区间段的插值函数。
		* @note：如果需要抛物线插值或者线性插值也可以直接调用该函数，该函数会根据输入的点数自动转到相应的求函数参数的接口。
		* @return：返回值为是否可以进行插值
		*/
		bool CubicSplineFunc(std::vector<ld::Point2D> point2D_input);

		/**
		* @params[in]：输入inputX为任意一个待计算点的x坐标
		* @params[out]：如果该点在插值闭区间内部，则需要输出该点落在插值函数上的y坐标。
		* @note：如果需要通过抛物线插值或者线性插值计算相应的函数值也可以直接调用该函数，该函数会根据输入的点数自动转到相应的插值函数。
		* @return：返回值为该点是否在插值点集所囊括的插值区间内
		*/
		bool CubicSplineValue(double inputX, double& inputY);  

		/**
		* @params[in]：输入inputX为任意一个待计算点的x坐标
		* @params[out]：如果该点在插值闭区间内部，则需要输出该点落在插值函数(两个输入点插值出一条直线)上的y坐标。
		* @return：返回值为该点是否在插值点集所囊括的插值区间内
		*/
		bool linearInterpolationValue(double inputX, double& inputY);

		/**
		* @params[in]：输入inputX为任意一个待计算点的x坐标
		* @params[out]：如果该点在插值闭区间内部，则需要输出该点落在插值函数(三个输入点插值出一条抛物线)上的y坐标。
		* @return：返回值为该点是否在插值点集所囊括的插值区间内
		*/
		bool parabolaInterpolationValue(double inputX, double& inputY);

		/**
		* @brief：对于三次样条插值，从类的外部访问每段区间函数的各项系数。(测试时想将每段求解的函数进行打印)
		*/
		std::vector<ld::CubicCofficience> getCubicSplineParams();

	private:
		std::vector<ld::Point2D> m_point2D;
		std::vector<CubicCofficience> m_cubicSplineParameter;//a, b, c, d.
		std::vector<double> m_h;
		std::vector<double> m_mV;
	};
}
#endif // !CUBIC_SPLINE_H

