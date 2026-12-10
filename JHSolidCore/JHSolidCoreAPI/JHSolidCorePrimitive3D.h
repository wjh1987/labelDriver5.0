/**
 *      JHSolidCore 基础3D模型生成接口
 *
 *      提供立方体、球体、圆柱、圆锥、圆台、棱柱、棱锥、圆环、椭球、楔体、
 *      管/管道、胶囊，以及通用拉伸体(Extrude)的3D三角面片模型生成。
 *      模型使用 JH::Model 类型表示，面片法线朝向模型外部。
 *      除拉伸体外，各基础体默认以 center 为几何中心、主轴沿 Z 轴生成。
 */
#ifndef JH_SOLID_CORE_PRIMITIVE_3D_H
#define JH_SOLID_CORE_PRIMITIVE_3D_H

#include "JHSolidCoreDef.h"

#include <algorithmBase/point3d.h>

namespace JH
{
	/**
	 *		基础3D模型生成参数
	 */
	struct Primitive3DOptions
	{
		int		radialSegments = 32;		// 圆周(经度)方向分段数(>=3)，球/柱/锥/台/环/管/胶囊使用
		int		heightSegments = 16;		// 高度(纬度)方向分段数(>=1)，球/椭球的纬度环使用
		int		tubularSegments = 24;		// 圆环管圆周分段数(>=3)，仅圆环使用
		double	suggestedEdgeLength = 0.0;	// 建议边长度(模型单位)，>0 时对面片进行细分使边长接近该值，<=0 时不细分
		bool	reverseNormal = false;		// 是否反转面片法线，false 时法线朝向模型外部
		bool	openEnded = false;			// 柱/锥/台/管是否不生成两端端面，仅生成侧面
	};

	/**
	 *		生成立方体(轴对齐长方体)
	 *@center			几何中心
	 *@width				沿 X 轴的宽度(>0)
	 *@height			沿 Y 轴的高度(>0)
	 *@depth				沿 Z 轴的深度(>0)
	 *@model				OUT 生成的模型(12 个三角形)
	 *@options			生成参数
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateBox(const ld::Point3D& center, double width, double height, double depth
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成球体(UV 球)
	 *@center			球心
	 *@radius			半径(>0)
	 *@model				OUT 生成的模型
	 *@options			radialSegments 为经度分段，heightSegments 为纬度分段
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateSphere(const ld::Point3D& center, double radius
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成圆柱体
	 *	轴线沿 Z 轴，中心截面位于 center.z，高度沿 Z 方向。
	 *@center			几何中心
	 *@radius			底面半径(>0)
	 *@height			高度(>0)
	 *@model				OUT 生成的模型
	 *@options			radialSegments 为圆周分段；openEnded=true 时不生成上下端面
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateCylinder(const ld::Point3D& center, double radius, double height
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成圆锥
	 *	轴线沿 Z 轴，底面位于 center.z - height/2，顶点位于 center.z + height/2。
	 *@center			几何中心
	 *@radius			底面半径(>0)
	 *@height			高度(>0)
	 *@model				OUT 生成的模型
	 *@options			radialSegments 为圆周分段；openEnded=true 时不生成底面
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateCone(const ld::Point3D& center, double radius, double height
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成圆台(截头圆锥)
	 *	轴线沿 Z 轴，下底半径 bottomRadius，上底半径 topRadius。
	 *@center			几何中心
	 *@bottomRadius		下底半径(>=0)
	 *@topRadius			上底半径(>=0)，上下底半径不可同时为 0
	 *@height			高度(>0)
	 *@model				OUT 生成的模型
	 *@options			radialSegments 为圆周分段；openEnded=true 时不生成上下端面
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateConeFrustum(const ld::Point3D& center
		, double bottomRadius, double topRadius, double height
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成正棱柱
	 *	底面为正 sides 边形(外接圆半径 radius)，轴线沿 Z 轴。
	 *@center			几何中心
	 *@radius			底面外接圆半径(>0)
	 *@sides				底面边数(>=3)
	 *@height			高度(>0)
	 *@model				OUT 生成的模型
	 *@options			openEnded=true 时不生成上下端面
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generatePrism(const ld::Point3D& center, double radius, int sides, double height
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成正棱锥
	 *	底面为正 sides 边形(外接圆半径 radius)，顶点位于上方，轴线沿 Z 轴。
	 *@center			几何中心
	 *@radius			底面外接圆半径(>0)
	 *@sides				底面边数(>=3)
	 *@height			高度(>0)
	 *@model				OUT 生成的模型
	 *@options			openEnded=true 时不生成底面
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generatePyramid(const ld::Point3D& center, double radius, int sides, double height
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成圆环
	 *	位于 center 的 XY 平面内，majorRadius 为环中心半径，minorRadius 为管半径。
	 *@center			几何中心
	 *@majorRadius		环中心半径(>0)
	 *@minorRadius		管半径(>0)
	 *@model				OUT 生成的模型
	 *@options			radialSegments 为环向分段，tubularSegments 为管圆周分段
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateTorus(const ld::Point3D& center, double majorRadius, double minorRadius
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成椭球
	 *@center			几何中心
	 *@semiX				X 方向半轴(>0)
	 *@semiY				Y 方向半轴(>0)
	 *@semiZ				Z 方向半轴(>0)
	 *@model				OUT 生成的模型
	 *@options			radialSegments 为经度分段，heightSegments 为纬度分段
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateEllipsoid(const ld::Point3D& center
		, double semiX, double semiY, double semiZ
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成楔体
	 *	底面 footprint 为 width(X) × height(Y)，沿 X 方向顶面倾斜：
	 *	  x = center.x - width/2 一侧顶面高度为 depth，x = center.x + width/2 一侧为 slopeDepth。
	 *	center 为楔体的几何中心。
	 *@center			几何中心
	 *@width				沿 X 轴的宽度(>0)
	 *@height			沿 Y 轴的高度(>0)
	 *@depth				沿 Z 轴的最大深度(>0)
	 *@slopeDepth		倾斜侧顶面深度(>0，且 <= depth)
	 *@model				OUT 生成的模型
	 *@options			生成参数
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateWedge(const ld::Point3D& center
		, double width, double height, double depth, double slopeDepth
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成管/管道(空心圆柱)
	 *	轴线沿 Z 轴，外半径 outerRadius，内半径 innerRadius。
	 *@center			几何中心
	 *@outerRadius		外半径(>0)
	 *@innerRadius		内半径(>=0，且 < outerRadius)
	 *@height			高度(>0)
	 *@model				OUT 生成的模型
	 *@options			radialSegments 为圆周分段；openEnded=true 时不生成两端环形端面
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateTube(const ld::Point3D& center
		, double outerRadius, double innerRadius, double height
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		生成胶囊体
	 *	由中间圆柱与两端半球组成，轴线沿 Z 轴。
	 *@center			几何中心
	 *@radius			半径(>0)
	 *@cylinderHeight	中间圆柱段高度(>=0)
	 *@model				OUT 生成的模型
	 *@options			radialSegments 为圆周分段，heightSegments 为半球纬度分段
	 *@return			成功返回Ok，参数无效返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateCapsule(const ld::Point3D& center, double radius, double cylinderHeight
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());

	/**
	 *		通用拉伸体生成
	 *	将一个平面多边形(polygon)沿 direction 方向拉伸，生成封闭实体。
	 *@polygon			平面多边形顶点序列(首尾无需闭合)，至少 3 个不共线点
	 *@direction			拉伸方向向量(非零)，长度即为拉伸高度
	 *@model				OUT 生成的模型
	 *@options			suggestedEdgeLength 可用于细分；reverseNormal 反转整体法线
	 *@return			成功返回Ok；多边形无效(点数不足、不共面、退化)或 direction 无效时返回InvalidInput
	 */
	DLL_API SolidCoreStatus extrude(const std::vector<ld::Point3D>& polygon, const ld::Point3D& direction
		, OUT Model& model, const Primitive3DOptions& options = Primitive3DOptions());
}

#endif // JH_SOLID_CORE_PRIMITIVE_3D_H
