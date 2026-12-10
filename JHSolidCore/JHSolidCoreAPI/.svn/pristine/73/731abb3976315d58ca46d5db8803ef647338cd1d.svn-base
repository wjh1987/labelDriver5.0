/**
 *      JHSolidCore 布尔运算接口
 *
 *      提供两个模型的交集、并集与差集计算。
 *      模型使用 JH::Model 类型表示，
 *      结果可能由多个互不连通的部分组成，按连通性分组返回。
 */
#ifndef JH_SOLID_CORE_BOOLEAN_H
#define JH_SOLID_CORE_BOOLEAN_H

#include "JHSolidCoreDef.h"

namespace JH
{
	/**
	 *		布尔运算类型
	 */
	enum class BooleanOperation
	{
		Intersection,	//交集: A ∩ B
		Union,			//并集: A ∪ B
		Difference,		//差集: A - B，从模型A中减去模型B
	};

	/**
	 *		布尔运算参数
	 */
	struct BooleanOptions
	{
		double	precision = 1e-6;	//几何计算精度(模型单位)，用于点重合、共面等判断
	};

	/**
	 *		模型布尔运算
	 *@modelA			模型A: 面片法线朝向模型外部
	 *@modelB			模型B: 面片法线朝向模型外部
	 *@operation		运算类型: 交集、并集、差集(A - B)
	 *@result			OUT 运算结果，按连通性分组返回，每个元素为一个连通体模型
	 *@options			运算参数
	 *@return			成功返回Ok，否则返回对应错误状态
	 *
	 *说明:
	 *		运算结果的面片法线朝向模型外部。
	 *		交集/差集结果为空时不视为错误，result为空且返回Ok。
	 *		任一模型为空时不做报错: 并集返回非空模型, 交集返回空, 差集返回模型A。
	 */
	DLL_API SolidCoreStatus computeBoolean(const Model& modelA
		, const Model& modelB
		, BooleanOperation operation, OUT std::vector<Model>& result
		, const BooleanOptions& options = BooleanOptions());

	/**
	 *		求交集: A ∩ B
	 */
	inline SolidCoreStatus computeIntersection(const Model& modelA
		, const Model& modelB
		, OUT std::vector<Model>& result
		, const BooleanOptions& options = BooleanOptions())
	{
		return computeBoolean(modelA, modelB, BooleanOperation::Intersection, result, options);
	}

	/**
	 *		求并集: A ∪ B
	 */
	inline SolidCoreStatus computeUnion(const Model& modelA
		, const Model& modelB
		, OUT std::vector<Model>& result
		, const BooleanOptions& options = BooleanOptions())
	{
		return computeBoolean(modelA, modelB, BooleanOperation::Union, result, options);
	}

	/**
	 *		求差集: A - B
	 */
	inline SolidCoreStatus computeDifference(const Model& modelA
		, const Model& modelB
		, OUT std::vector<Model>& result
		, const BooleanOptions& options = BooleanOptions())
	{
		return computeBoolean(modelA, modelB, BooleanOperation::Difference, result, options);
	}
}

#endif // JH_SOLID_CORE_BOOLEAN_H
