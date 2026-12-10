/**
 *      JHSolidCore 模型基础工具接口
 *
 *      提供模型到 Z=0 平面的转移，以及按连通性拆分模型。
 *      模型使用 JH::Model 类型表示。
 */
#ifndef JH_SOLID_CORE_MODEL_H
#define JH_SOLID_CORE_MODEL_H

#include "JHSolidCoreDef.h"

namespace JH
{
	/**
	 *		将模型平移到 Z=0 平面上
	 *	仅对模型做整体平移，不做任何缩放、旋转或形变:
	 *	  1. 将模型最低点沿 Z 轴平移到 Z=0 平面;
	 *	  2. 计算位于 Z=0 平面上的面片的重心, 再将重心平移到 (0,0,0)。
	 *@model			输入模型
	 *@result			OUT 平移后的模型, 最低点位于 Z=0 且底部重心位于原点
	 *@return			成功返回Ok；输入为空或包含无效顶点时返回InvalidInput
	 */
	DLL_API SolidCoreStatus moveToZPlane(const Model& model, OUT Model& result);

	/**
	 *		将模型按连通性进行分组
	 *	输入一个模型，输出一个或若干个互不连通的模型。
	 *	两个面片若存在共享顶点(在 precision 容差内)，则视为属于同一个连通体。
	 *@model			输入模型
	 *@result			OUT 连通体集合，每个元素为一个连通的模型
	 *@precision		顶点重合判断精度(模型单位)
	 *@return			成功返回Ok；输入为空或 precision 无效时返回InvalidInput
	 */
	DLL_API SolidCoreStatus splitByConnectivity(const Model& model
		, OUT std::vector<Model>& result, double precision = 1e-6);
}

#endif // JH_SOLID_CORE_MODEL_H
