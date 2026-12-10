/**
 *      JHSolidCore 基础2D模型生成接口
 *
 *      提供圆、矩形、三角形、正多边形、椭圆的2D面片模型生成。
 *      模型使用 JH::Model 类型表示，
 *      面片位于 options.z 指定的平面内(默认 z = 0 的XY平面)，
 *      面片法线默认朝向 +Z。
 */
#ifndef JH_SOLID_CORE_PRIMITIVE_H
#define JH_SOLID_CORE_PRIMITIVE_H

#include "JHSolidCoreDef.h"
#include <algorithmBase/point2d.h>

namespace JH
{
	/**
	 *		基础2D模型生成参数
	 */
	struct PrimitiveOptions
	{
		int		segments = 64;			//圆、椭圆的圆周分段数(>=3)，分段越多越接近真实曲线
		double	z = 0.0;				//生成面片所在平面的Z坐标
		double	angle = 0.0;			//圆、矩形、正多边形、椭圆绕中心逆时针旋转的角度(度)，三角形忽略该参数
		bool	reverseNormal = false;	//是否反转面片法线，false时法线朝向+Z
		double	suggestedEdgeLength = 0.0;	//建议边长度(模型单位)，>0时对填充面片进行细分使边长接近该值，<=0时不做细分
	};

	/**
	 *		生成圆面片模型
	 *@center			圆心(仅使用x/y坐标，z由options.z指定)
	 *@radius			半径(>0)
	 *@model			OUT 生成的模型，由圆心与相邻两个圆周点构成扇形三角形
	 *@options			生成参数
	 *@return			成功返回Ok，参数无效(半径<=0、分段数<3等)返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateCircle(const ld::Point2D& center, double radius
		, OUT Model& model
		, const PrimitiveOptions& options = PrimitiveOptions());

	/**
	 *		生成矩形面片模型
	 *@center			矩形中心(仅使用x/y坐标，z由options.z指定)
	 *@width			沿X轴的宽度(>0)
	 *@height			沿Y轴的高度(>0)
	 *@model			OUT 生成的模型，由两个三角形组成
	 *@options			生成参数
	 *@return			成功返回Ok，参数无效(宽度或高度<=0等)返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateRectangle(const ld::Point2D& center, double width, double height
		, OUT Model& model
		, const PrimitiveOptions& options = PrimitiveOptions());

	/**
	 *		生成梯形面片模型
	 *@center			梯形中心(仅使用x/y坐标，z由options.z指定)
	 *@bottomWidth		下底宽度(>0)，未旋转时沿X轴，关于中心竖直线对称
	 *@topWidth			上底宽度(>0)，未旋转时沿X轴，关于中心竖直线对称
	 *@height			两底边之间的垂直高度(>0)，未旋转时沿Y轴
	 *@model			OUT 生成的模型，由两个三角形组成
	 *@options			生成参数
	 *@return			成功返回Ok，参数无效(底宽或高度<=0等)返回InvalidInput
	 *
	 *说明:
	 *		未旋转时两底边水平，构成等腰梯形；topWidth 等于 bottomWidth 时退化为矩形。
	 */
	DLL_API SolidCoreStatus generateTrapezoid(const ld::Point2D& center, double bottomWidth, double topWidth
		, double height
		, OUT Model& model
		, const PrimitiveOptions& options = PrimitiveOptions());

	/**
	 *		生成平行四边形面片模型
	 *@center			平行四边形中心(仅使用x/y坐标，z由options.z指定)
	 *@baseWidth		底边宽度(>0)，未旋转时沿X轴
	 *@height			垂直高度(>0)，未旋转时沿Y轴
	 *@skew				上底相对下底的水平偏移量，正值向右偏移；为0时退化为矩形
	 *@model			OUT 生成的模型，由两个三角形组成
	 *@options			生成参数
	 *@return			成功返回Ok，参数无效(底宽或高度<=0等)返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateParallelogram(const ld::Point2D& center, double baseWidth, double height
		, double skew
		, OUT Model& model
		, const PrimitiveOptions& options = PrimitiveOptions());

	/**
	 *		生成三角形面片模型
	 *@pointA			顶点A(仅使用x/y坐标，z由options.z指定)
	 *@pointB			顶点B
	 *@pointC			顶点C
	 *@model			OUT 生成的模型，仅包含一个三角形
	 *@options			生成参数
	 *@return			成功返回Ok，三点共线等退化情况返回InvalidInput
	 *
	 *说明:
	 *		顶点按逆时针顺序传入时法线朝向+Z，顺时针顺序时法线朝向-Z。
	 */
	DLL_API SolidCoreStatus generateTriangle(const ld::Point2D& pointA, const ld::Point2D& pointB
		, const ld::Point2D& pointC
		, OUT Model& model
		, const PrimitiveOptions& options = PrimitiveOptions());

	/**
	 *		生成正多边形面片模型
	 *@center			多边形中心(仅使用x/y坐标，z由options.z指定)
	 *@radius			外接圆半径(>0)
	 *@sides				边数(>=3)
	 *@model			OUT 生成的模型，由中心与相邻两个顶点构成扇形三角形
	 *@options			生成参数
	 *@return			成功返回Ok，参数无效(半径<=0、边数<3等)返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateRegularPolygon(const ld::Point2D& center, double radius, int sides
		, OUT Model& model
		, const PrimitiveOptions& options = PrimitiveOptions());

	/**
	 *		生成椭圆面片模型
	 *@center				椭圆中心(仅使用x/y坐标，z由options.z指定)
	 *@semiMajorAxis		长半轴(>0)，未旋转时沿X轴
	 *@semiMinorAxis		短半轴(>0)，未旋转时沿Y轴
	 *@model				OUT 生成的模型，由中心与相邻两个椭圆周点构成扇形三角形
	 *@options				生成参数
	 *@return				成功返回Ok，参数无效(半轴<=0、分段数<3等)返回InvalidInput
	 */
	DLL_API SolidCoreStatus generateEllipse(const ld::Point2D& center
		, double semiMajorAxis, double semiMinorAxis
		, OUT Model& model
		, const PrimitiveOptions& options = PrimitiveOptions());
}

#endif // JH_SOLID_CORE_PRIMITIVE_H
