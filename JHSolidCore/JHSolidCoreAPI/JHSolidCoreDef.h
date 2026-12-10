/**
 *      JHSolidCore 基础库公共定义
 *
 *      定义返回状态与模型类型；动态库导出使用ossLib的DLL_API(ossDll.h):
 *      编译JHSolidCore动态库时定义 _USRDLL 或 DEC_EXPORT，
 *      调用方未定义时按导入方式声明。
 *      模型使用 JH::Model 类型表示。
 */
#ifndef JH_SOLID_CORE_DEF_H
#define JH_SOLID_CORE_DEF_H

#include <vector>

#include <ossType.h>
#include <ossDll.h>
#include <algorithmBase/triangle.h>

namespace JH
{
	/**
	 *		接口返回状态
	 */
	enum class SolidCoreStatus
	{
		Ok = 0,					//成功
		InvalidInput,			//输入无效: 空模型、退化面片(面积为零)等
		ComputationFailed,		//几何计算失败
		Cancelled,				//任务被取消(仅异步接口)
	};

	/**
	 *		三角面片模型: 由三角面片集合表示的模型
	 */
	struct Model
	{
		/**
		 *		三角面片集合，面片法线朝向模型外部
		 */
		std::vector<ld::Triangle3D>		triangles;
		std::vector<ld::LineSegment>	segments;
		std::vector<ld::Point3D>		points;
		std::string  name;
	};
}

#endif // JH_SOLID_CORE_DEF_H
