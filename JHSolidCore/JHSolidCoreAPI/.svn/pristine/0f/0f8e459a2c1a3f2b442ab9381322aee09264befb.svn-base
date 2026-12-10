/**
 *      JHSolidCore 平面切分接口
 *
 *      按平面方程 ax + by + cz + d = 0 将模型切分为两半，
 *      模型使用 JH::Model 类型表示，
 *      每一半按连通性分组返回。
 */
#ifndef JH_SOLID_CORE_SPLIT_H
#define JH_SOLID_CORE_SPLIT_H

#include "JHSolidCoreDef.h"
#include <algorithmBase/plane.h>

namespace JH
{
	/**
	 *		平面切分参数
	 */
	struct SplitOptions
	{
		double	precision = 1e-6;	//几何计算精度(模型单位)，用于点重合、共面等判断
		bool	generateCaps = true;	//是否在切面上生成封口面片，使两半均为封闭模型
	};

	/**
	 *		平面切分结果
	 */
	struct SplitResult
	{
		/**
		 *		平面法线正侧: ax + by + cz + d > 0
		 *		按连通性分组，每个元素为一个连通体模型
		 */
		std::vector<Model>	positiveSide;

		/**
		 *		平面法线反侧: ax + by + cz + d < 0
		 *		按连通性分组，每个元素为一个连通体模型
		 */
		std::vector<Model>	negativeSide;
	};

	/**
	 *		按平面方程将模型切分为两半
	 *		平面方程: ax + by + cz + d = 0
	 *@model			待切分模型
	 *@plane			切平面，plane.m_a/m_b/m_c/m_d 对应方程系数a/b/c/d
	 *@result			OUT 切分结果，两侧均按连通性分组返回
	 *@options			切分参数
	 *@return			成功返回Ok，否则返回对应错误状态
	 *
	 *说明:
	 *		与平面相交的面片在交线处被裁剪后分别归入两侧。
	 *		完全位于一侧时不报错，另一侧result为空。
	 *		options.generateCaps为true时，在切面上生成封口面片，
	 *		输入模型封闭时可保证两半均为封闭模型。
	 *		完全位于切平面上的面片，按面片法线与平面法线的方向归入正侧或反侧，
	 *		无法判断时归入反侧。
	 */
	DLL_API SolidCoreStatus splitByPlane(const Model& model
		, const ld::Plane3D& plane, OUT SplitResult& result
		, const SplitOptions& options = SplitOptions());

	/**
	 *		按平面方程 ax + by + cz + d = 0 将模型切分为两半
	 *@model			待切分模型
	 *@a				平面方程系数a
	 *@b				平面方程系数b
	 *@c				平面方程系数c
	 *@d				平面方程系数d
	 *@result			OUT 切分结果，两侧均按连通性分组返回
	 *@options			切分参数
	 *@return			成功返回Ok，否则返回对应错误状态
	 */
	DLL_API SolidCoreStatus splitByPlane(const Model& model
		, double a, double b, double c, double d
		, OUT SplitResult& result, const SplitOptions& options = SplitOptions());
}

#endif // JH_SOLID_CORE_SPLIT_H
