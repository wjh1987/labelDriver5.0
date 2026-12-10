/**
 *      JHSolidCore 区域填充接口
 *
 *      提供多边形内部与环形区域的填充，输入为 ld::LineSegment 线段集合，
 *      输出使用 JH::Model 类型表示的面片模型，
 *      面片法线朝向 +Z。
 */
#ifndef JH_SOLID_CORE_FILL_H
#define JH_SOLID_CORE_FILL_H

#include "JHSolidCoreDef.h"
#include <algorithmBase/lineSegment.h>

namespace JH
{
	/**
	 *		区域填充参数
	 */
	struct FillOptions
	{
		double	precision = 1e-6;			//几何计算精度(模型单位)，用于点重合、共线等判断
		double	suggestedEdgeLength = 0.0;	//建议边长度(模型单位)，>0时对填充面片进行细分使边长接近该值，<=0时不做细分
	};

	/**
	 *		填充多边形内部
	 *@boundary			多边形边界线段，需首尾相连构成闭合环，且位于同一平面内
	 *@model			OUT 填充得到的模型
	 *@options			填充参数
	 *@return			成功返回Ok；边界为空、未闭合、退化为线或三角化失败时返回对应错误状态
	 */
	DLL_API SolidCoreStatus fillPolygon(const std::vector<ld::LineSegment>& boundary
		, OUT Model& model
		, const FillOptions& options = FillOptions());

	/**
	 *		填充环形区域
	 *@outerBoundary	外边界线段，需首尾相连构成闭合环，且位于同一平面内
	 *@innerBoundary	内边界线段，需首尾相连构成闭合环，且与外边界位于同一平面内
	 *@model			OUT 填充得到的模型，仅包含外边界与内边界之间的区域
	 *@options			填充参数
	 *@return			成功返回Ok；内外边界为空、未闭合、内外边界相交或三角化失败时返回对应错误状态
	 *
	 *说明:
	 *		内边界包围的区域不生成面片。
	 */
	DLL_API SolidCoreStatus fillRing(const std::vector<ld::LineSegment>& outerBoundary
		, const std::vector<ld::LineSegment>& innerBoundary
		, OUT Model& model
		, const FillOptions& options = FillOptions());

	/**
	 *		从一组互不相交的边界中挑选出内边界与外边界
	 *	给定一组位于同一平面内、两两互不相交的闭合边界, 将其划分为外边界与内边界两类并分别返回。
	 *@boundaries			输入边界集合, 每个元素为一条首尾相连构成闭合环的边界线段; 各边界之间互不相交
	 *@outerBoundaries		OUT 外边界集合: 不被其它任何边界包含的边界
	 *@innerBoundaries		OUT 内边界集合: 被至少一个其它边界包含的边界
	 *@return				成功返回Ok; 输入为空或存在未闭合/退化边界时返回对应错误状态
	 *
	 *说明:
	 *		外边界定义: 不被 boundaries 中其它任何边界包含的边界。
	 *		内边界定义: 被 boundaries 中至少一个其它边界包含的边界。
	 *		对于多层嵌套(如 A 包含 B 包含 C), A 归类为外边界, B 与 C 均归类为内边界。
	 *		输入须保证各边界互不相交且位于同一平面内, 否则结果未定义。
	 */
	DLL_API SolidCoreStatus pickBoundaries(const std::vector<ld::LineSegment>& boundaries
		, OUT std::vector<std::vector<ld::LineSegment>>& outerBoundaries
		, OUT std::vector<std::vector<ld::LineSegment>>& innerBoundaries);

	/**
	 *		异步填充任务句柄(不透明)
	 *	由 fillPolygonAsync / fillRingAsync 返回, 用于取消、等待与释放。
	 *	句柄无效时为 nullptr。
	 */
	struct FillTask;
	typedef FillTask* FillTaskHandle;

	/**
	 *		异步填充回调信息
	 *	每次触发 FillProgressCallback 时透传给调用方的数据。
	 */
	struct FillProgressInfo
	{
		const Model*	model;			//填充结果模型(由任务内部持有): 进度更新时为部分结果, 任务结束时为最终结果; 该指针在任务存活期间(releaseFillTask 之前)有效, 无数据时为 nullptr
		double			progress;		//当前进度, 取值 [0, 1]; 1.0 表示任务成功结束
		const char*		description;	//描述信息: 阶段说明 / 完成或失败原因等, 仅在本次回调调用期间有效
		void*			userData;		//注册异步任务时透传的用户数据
	};

	/**
	 *		异步填充进度/完成回调(合并)
	 *	进度上报与任务完成共用同一个回调。
	 *@info	回调信息, 包含结果模型、进度、描述信息与用户数据
	 *@return	返回 true 继续执行; 返回 false 请求取消任务
	 *
	 *说明:
	 *		回调在内部工作线程上触发, 实现需保证线程安全。
	 *		任务结束时会触发最后一次回调: 成功时 progress == 1.0;
	 *		取消或失败时 progress < 1.0, 具体原因见 description, 最终状态可通过 waitFill 获取。
	 *		info.description 等字符串仅在本次回调调用期间有效, 不得缓存;
	 *		info.model 指针在任务释放(releaseFillTask)前持续有效, 需在释放前读取或拷贝。
	 */
	typedef bool (*FillProgressCallback)(const FillProgressInfo& info);

	/**
	 *		异步填充多边形内部
	 *	接口语义与 fillPolygon 相同, 但在内部工作线程上执行, 并通过统一回调上报进度与完成。
	 *		填充结果模型不再以 OUT 参数返回, 统一通过回调的 info.model 交付。
	 *@boundary		多边形边界线段(同 fillPolygon), 函数内部会拷贝一份, 调用返回后即可释放
	 *@options		填充参数
	 *@callback		进度/完成回调, 可为 nullptr(不上报); 通过 info.model 可读取当前(尚未完成)的模型, 任务结束时为最终结果
	 *@userData		透传给回调的用户数据
	 *@return		成功返回非空任务句柄; 输入在启动前即判定无效(如边界为空)时返回 nullptr,
	 *				此时不会触发任何回调。返回非空句柄后, 调用方最终需调用 releaseFillTask 释放。
	 *
	 *说明:
	 *		结果模型由任务内部持有, 在 releaseFillTask 之前有效; 需在回调或 waitFill 返回后、释放前读取。
	 */
	DLL_API FillTaskHandle fillPolygonAsync(const std::vector<ld::LineSegment>& boundary
		, const FillOptions& options
		, FillProgressCallback callback
		, void* userData);

	/**
	 *		异步填充环形区域
	 *	接口语义与 fillRing 相同, 但在内部工作线程上执行, 并通过统一回调上报进度与完成。
	 *		填充结果模型不再以 OUT 参数返回, 统一通过回调的 info.model 交付。
	 *@outerBoundary	外边界线段, 函数内部拷贝, 调用返回后即可释放
	 *@innerBoundary	内边界线段, 函数内部拷贝, 调用返回后即可释放
	 *@options			填充参数
	 *@callback		进度/完成回调, 可为 nullptr(不上报); 通过 info.model 可读取当前(尚未完成)的模型, 任务结束时为最终结果
	 *@userData		透传给回调的用户数据
	 *@return			非空任务句柄; 启动前失败返回 nullptr。返回非空后需调用 releaseFillTask 释放。
	 */
	DLL_API FillTaskHandle fillRingAsync(const std::vector<ld::LineSegment>& outerBoundary
		, const std::vector<ld::LineSegment>& innerBoundary
		, const FillOptions& options
		, FillProgressCallback callback
		, void* userData);

	/**
	 *		请求取消异步填充任务
	 *@task	任务句柄, 可为 nullptr(安全忽略)
	 *
	 *说明:
	 *		设置取消标志后立即返回, 不阻塞等待。工作线程在安全点检测到取消后会尽快结束,
	 *		回调仍会触发最后一次(description 说明取消), 最终状态可通过 waitFill 获取。对已完成的任务调用安全无效。
	 */
	DLL_API void cancelFill(FillTaskHandle task);

	/**
	 *		阻塞等待异步填充任务完成
	 *@task	任务句柄, 可为 nullptr(直接返回 Ok)
	 *@return	任务最终状态; task 为 nullptr 时返回 Ok
	 *
	 *说明:
	 *		可在任意线程调用。若已调用 cancelFill, 将等到任务实际结束并返回 Cancelled。
	 *		返回后任务已结束, 最终结果模型通过回调的 info.model 交付(在 releaseFillTask 前有效)。
	 */
	DLL_API SolidCoreStatus waitFill(FillTaskHandle task);

	/**
	 *		释放异步填充任务
	 *@task	任务句柄, 可为 nullptr(安全忽略)
	 *
	 *说明:
	 *		若任务尚未完成, 内部会先取消并等待其结束, 再释放资源。
	 *		调用后 task 失效, 不可再用于 cancelFill / waitFill。
	 *		在回调结束之后调用不会等待, 直接释放。
	 */
	DLL_API void releaseFillTask(FillTaskHandle task);
}

#endif // JH_SOLID_CORE_FILL_H
