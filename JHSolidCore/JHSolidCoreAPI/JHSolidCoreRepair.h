/**
 *      JHSolidCore 模型修复接口
 *
 *      提供常见三角网格缺陷的检测与修复，缺陷使用专业术语命名:
 *      1. 孔洞边界(Hole Boundary):         仅被一个面片使用的边构成的闭合边界环
 *      2. T型接缝(T-Junction):             顶点落在另一条边内部形成的悬挂节点
 *      3. 非流形边(Non-Manifold Edge):     一条边被超过两个面片共用
 *      4. 法线不一致(Inconsistent Normal): 面片绕序与相邻面片相反，或法线背离模型外侧
 *      5. 孤立连通分量(Isolated Component): 与主体分离的独立连通体
 *      6. 狭长面片(Sliver Face):           长宽比过大的超薄三角形
 *      7. 自交(Self-Intersection):         两个面片相互穿透形成的交线
 *      8. 重复面片(Duplicate Face):        顶点集合相同的重复面片
 *      9. 退化面片(Degenerate Face):       内角极小(针状)或极大(钝角)导致面积趋于零的三角形
 *
 *      模型使用 JH::Model 类型表示。
 */
#ifndef JH_SOLID_CORE_REPAIR_H
#define JH_SOLID_CORE_REPAIR_H

#include "JHSolidCoreDef.h"

namespace JH
{
	/**
	 *		网格缺陷类型
	 */
	enum class MeshDefectType
	{
		HoleBoundary,			//孔洞边界(Hole Boundary)
		TJunction,				//T型接缝(T-Junction)
		NonManifoldEdge,		//非流形边(Non-Manifold Edge)
		InconsistentNormal,		//法线不一致(Inconsistent Normal)
		IsolatedComponent,		//孤立连通分量(Isolated Component)
		SliverFace,				//狭长面片(Sliver Face)
		SelfIntersection,		//自交(Self-Intersection)
		DuplicateFace,			//重复面片(Duplicate Face)
		DegenerateFace,			//退化面片(Degenerate Face)
	};

	/**
	 *		缺陷检测/修复参数
	 */
	struct MeshRepairOptions
	{
		double	precision = 1e-6;			//顶点重合、点在线段上等判断精度(模型单位)
		double	sliverAspectRatio = 50.0;	//狭长面片阈值: 最长边与最短高之比，超过该值判定为狭长面片
		double	minAngle = 0.01;				//退化面片最小内角阈值(度)，小于该值判定为退化(针状)
		double	maxAngle = 179.99;			//退化面片最大内角阈值(度)，大于该值判定为退化(钝角)
	};

	/**
	 *		单个网格缺陷
	 */
	struct MeshDefect
	{
		MeshDefectType				type = MeshDefectType::HoleBoundary;	//缺陷类型
		std::vector<ld::Point3D>	points;		//关键点: 孔洞边界点(有序)、T型接缝悬挂点
		std::vector<ld::LineSegment> edges;		//关键边: 孔洞边界边、T型接缝所在长边、非流形边
		std::vector<ld::Triangle3D>	triangles;	//关键面片: 法线不一致面片、孤立分量面片、狭长面片
		double						metric = 0.0;	//度量值: 孔洞周长、狭长面片长宽比、孤立分量体积
		int							count = 0;		//数量: 边界点数、非流形边连接面片数、缺陷面片数
	};

	/**
	 *		检测孔洞边界(Hole Boundary)
	 *		返回所有只被一个面片使用的边组成的闭合边界环，每个环为一个缺陷。
	 *		points 为有序边界点，edges 为边界边，metric 为环周长，count 为边界点数。
	 */
	DLL_API SolidCoreStatus detectHoleBoundaries(const Model& model
		, OUT std::vector<MeshDefect>& defects
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		修复孔洞边界(Hole Boundary): 对每个闭合边界环三角化补面
	 *		补面法线朝模型外侧，与原面片绕序保持一致。
	 */
	DLL_API SolidCoreStatus repairHoleBoundaries(const Model& model
		, OUT Model& result
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		检测T型接缝(T-Junction)
	 *		返回所有落在其他边内部(而非端点)的顶点，每个悬挂点为一个缺陷。
	 *		points 为悬挂点，edges 为悬挂点所在的长边，count 为该边连接的面片数。
	 */
	DLL_API SolidCoreStatus detectTJunctionEdges(const Model& model
		, OUT std::vector<MeshDefect>& defects
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		修复T型接缝(T-Junction): 在悬挂点处拆分长边所在的面片
	 *		使悬挂点成为共享顶点，消除裂缝。
	 */
	DLL_API SolidCoreStatus repairTJunctionEdges(const Model& model
		, OUT Model& result
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		检测非流形边(Non-Manifold Edge)
	 *		返回所有被超过两个面片共用的边，每条边为一个缺陷。
	 *		edges 为非流形边，count 为该边连接的面片数。
	 */
	DLL_API SolidCoreStatus detectNonManifoldEdges(const Model& model
		, OUT std::vector<MeshDefect>& defects
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		修复非流形边(Non-Manifold Edge): 清理冗余面片
	 *		每条非流形边保留一对绕序相反的面片，删除其余面片，使每条边最多被两个面片共用。
	 *		被删除面片处形成的孔洞可继续调用 repairHoleBoundaries 修补。
	 */
	DLL_API SolidCoreStatus repairNonManifoldEdges(const Model& model
		, OUT Model& result
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		检测法线不一致(Inconsistent Normal)
	 *		按连通分量检查面片绕序，并依据有向体积判断整体朝向是否朝外；
	 *		同时检查面片存储法线与绕序是否一致。每个存在缺陷的连通体为一个缺陷，
	 *		triangles 为需要翻转的原始面片，metric 为修复后的连通体体积。
	 */
	DLL_API SolidCoreStatus detectInconsistentNormals(const Model& model
		, OUT std::vector<MeshDefect>& defects
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		修复法线不一致(Inconsistent Normal)
	 *		统一各连通体的面片绕序使相邻面片绕序相反，封闭连通体保证法线朝外，
	 *		并按绕序重新计算面片法线。
	 */
	DLL_API SolidCoreStatus repairInconsistentNormals(const Model& model
		, OUT Model& result
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		检测孤立连通分量(Isolated Component)
	 *		除面片数最多的主连通体外，其余每个连通体为一个缺陷。
	 *		triangles 为该连通体的全部面片，count 为面片数，metric 为该连通体体积。
	 */
	DLL_API SolidCoreStatus detectIsolatedComponents(const Model& model
		, OUT std::vector<MeshDefect>& defects
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		修复孤立连通分量(Isolated Component)
	 *		仅保留面片数最多的主连通体，移除其余孤立连通体。
	 */
	DLL_API SolidCoreStatus repairIsolatedComponents(const Model& model
		, OUT Model& result
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		检测狭长面片(Sliver Face)
	 *		最长边与最短高之比超过 options.sliverAspectRatio 的三角形为一个缺陷。
	 *		triangles 为该面片，metric 为长宽比，count 为1。
	 */
	DLL_API SolidCoreStatus detectSliverFaces(const Model& model
		, OUT std::vector<MeshDefect>& defects
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		修复狭长面片(Sliver Face): 折叠狭长面片的最短边
	 *		将最短边两个端点合并到中点，去除退化面片，迭代至不再产生狭长面片或达到迭代上限。
	 */
	DLL_API SolidCoreStatus repairSliverFaces(const Model& model
		, OUT Model& result
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		检测自交(Self-Intersection)
	 *		返回所有相互穿透的面片对(非共享顶点、非相邻的面对面)，每对为一个缺陷。
	 *		triangles 为相交的两个面片，count 为2。
	 */
	DLL_API SolidCoreStatus detectSelfIntersections(const Model& model
		, OUT std::vector<MeshDefect>& defects
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		修复自交(Self-Intersection): 沿交线拆分相交面片
	 *		移除位于模型内部的穿透片段，保留模型外表面，按交线重新三角化。
	 */
	DLL_API SolidCoreStatus repairSelfIntersections(const Model& model
		, OUT Model& result
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		检测重复面片(Duplicate Face)
	 *		顶点集合相同(在 options.precision 容差内)的面片构成一组，每组为一个缺陷。
	 *		triangles 为该组的全部面片(含应保留的一个)，count 为组内面片数。
	 */
	DLL_API SolidCoreStatus detectDuplicateFaces(const Model& model
		, OUT std::vector<MeshDefect>& defects
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		修复重复面片(Duplicate Face): 每组仅保留一个面片
	 *		删除其余重复面片，保留面片的绕序与原模型一致。
	 */
	DLL_API SolidCoreStatus repairDuplicateFaces(const Model& model
		, OUT Model& result
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		检测退化面片(Degenerate Face)
	 *		内角小于 options.minAngle(针状)或大于 options.maxAngle(钝角)的三角形为一个缺陷。
	 *		triangles 为该面片，metric 为触发判定的内角(度)，count 为满足的判据数(1或2)。
	 */
	DLL_API SolidCoreStatus detectDegenerateFaces(const Model& model
		, OUT std::vector<MeshDefect>& defects
		, const MeshRepairOptions& options = MeshRepairOptions());

	/**
	 *		修复退化面片(Degenerate Face): 折叠退化面片的最短边
	 *		将最短边两个端点合并到中点，去除退化面片，迭代至不再产生退化面片或达到迭代上限。
	 */
	DLL_API SolidCoreStatus repairDegenerateFaces(const Model& model
		, OUT Model& result
		, const MeshRepairOptions& options = MeshRepairOptions());

	// ========================== 异步批量缺陷检测 ==========================

	/**
	 *		批量检测阶段序号
	 *		detectAllDefectsAsync 将 9 种缺陷按以下顺序依次检测：
	 *		HoleBoundary → TJunction → NonManifoldEdge → InconsistentNormal
	 *		→ IsolatedComponent → SliverFace → SelfIntersection → DuplicateFace → DegenerateFace
	 */
	enum class MeshDetectStage : int
	{
		HoleBoundary = 1,
		TJunction,
		NonManifoldEdge,
		InconsistentNormal,
		IsolatedComponent,
		SliverFace,
		SelfIntersection,
		DuplicateFace,
		DegenerateFace,
	};

	/**
	 *		异步批量检测任务句柄(不透明)
	 *	由 detectAllDefectsAsync 返回，用于取消、等待与释放。
	 *	句柄无效时为 nullptr。
	 */
	struct DetectAllTask;
	typedef DetectAllTask* DetectAllTaskHandle;

	/**
	 *		异步批量检测进度/结果回调信息
	 *	每次触发 DetectAllProgressCallback 时透传给调用方的数据。
	 */
	struct DetectAllProgressInfo
	{
		double								progress;		//当前进度 [0, 1]; 1.0 表示全部阶段完成
		const char*							description;	//阶段描述/完成原因等，仅在本次回调期间有效
		MeshDetectStage						currentStage;	//当前阶段序号 (1..9)
		int									totalStages;	//总阶段数 (固定为 9)
		int									pointsCount;	//累计发现的缺陷关键点总数(所有已执行阶段)
		int									edgesCount;		//累计发现的缺陷关键边总数(所有已执行阶段)
		int									facesCount;		//累计发现的缺陷关键面总数(所有已执行阶段)
		const std::vector<MeshDefect>*		defects;		//累计发现的全部缺陷集合(由任务内部持有), 回调期间有效
		void*								userData;		//注册异步任务时透传的用户数据
	};

	/**
	 *		异步批量检测进度/完成回调
	 *	进度上报与任务完成共用同一个回调。
	 *	每次阶段开始、阶段结束、长循环心跳均会触发回调。
	 *@info	回调信息, 包含进度、阶段描述、累计缺陷集合及点/边/面计数
	 *@return	返回 true 继续执行; 返回 false 请求取消任务
	 *
	 *说明:
	 *		回调在内部工作线程上触发, 实现需保证线程安全。
	 *		任务结束时会触发最后一次回调: 成功时 progress == 1.0, description 为 "批量检测完成";
	 *		取消或失败时 progress < 1.0, description 说明原因; 最终状态可通过 waitDetectAll 获取。
	 *		info.description 字符串仅在本次回调调用期间有效, 不得缓存;
	 *		info.defects 指针在任务释放(releaseDetectAllTask)前持续有效, 需在释放前读取或拷贝。
	 */
	typedef bool (*DetectAllProgressCallback)(const DetectAllProgressInfo& info);

	/**
	 *		启动异步批量缺陷检测
	 *	依次检测全部 9 种 MeshDefectType, 每阶段开始与结束均通过回调上报进度与累计缺陷。
	 *		检测结果不再以 OUT 参数返回, 统一通过回调 info.defects 交付。
	 *@model		输入模型, 函数内部会拷贝一份, 调用返回后即可释放
	 *@options		检测参数
	 *@callback		进度/完成回调, 可为 nullptr(不上报); 通过 info.defects 可读取当前累计缺陷集合, 任务结束时为完整结果
	 *@userData		透传给回调的用户数据
	 *@return		成功返回非空任务句柄; 输入在启动前即判定无效(如空模型、参数非法)时返回 nullptr,
	 *				此时不会触发任何回调。返回非空句柄后, 调用方最终需调用 releaseDetectAllTask 释放。
	 *
	 *说明:
	 *		检测结果集合由任务内部持有, 在 releaseDetectAllTask 之前有效; 需在回调或 waitDetectAll 返回后、释放前读取。
	 */
	DLL_API DetectAllTaskHandle detectAllDefectsAsync(const Model& model
		, const MeshRepairOptions& options
		, DetectAllProgressCallback callback
		, void* userData);

	/**
	 *		请求取消异步批量检测任务
	 *@task	任务句柄, 可为 nullptr(安全忽略)
	 *
	 *说明:
	 *		设置取消标志后立即返回, 不阻塞等待。工作线程在下一个安全点(阶段切换或内部心跳)
	 *		检测到取消后会尽快结束。回调仍会触发最后一次(description 说明取消), 最终状态可通过 waitDetectAll 获取。
	 *		对已完成的任务调用安全无效。
	 */
	DLL_API void cancelDetectAll(DetectAllTaskHandle task);

	/**
	 *		阻塞等待异步批量检测任务完成
	 *@task	任务句柄, 可为 nullptr(直接返回 Ok)
	 *@return	任务最终状态; task 为 nullptr 时返回 Ok
	 *
	 *说明:
	 *		可在任意线程调用。若已调用 cancelDetectAll, 将等到任务实际结束并返回 Cancelled。
	 *		返回后任务已结束, 最终结果集合通过回调 info.defects 交付(在 releaseDetectAllTask 前有效)。
	 */
	DLL_API SolidCoreStatus waitDetectAll(DetectAllTaskHandle task);

	/**
	 *		释放异步批量检测任务
	 *@task	任务句柄, 可为 nullptr(安全忽略)
	 *
	 *说明:
	 *		若任务尚未完成, 内部会先取消并等待其结束, 再释放资源。
	 *		调用后 task 失效, 不可再用于 cancelDetectAll / waitDetectAll。
	 *		在回调结束之后调用不会等待, 直接释放。
	 */
	DLL_API void releaseDetectAllTask(DetectAllTaskHandle task);

	// ========================== 异步批量缺陷修复 ==========================

	/**
	 *		异步批量修复任务句柄(不透明)
	 *	由 repairAllDefectsAsync 返回, 用于取消、等待与释放。
	 *	句柄无效时为 nullptr。
	 */
	struct RepairAllTask;
	typedef RepairAllTask* RepairAllTaskHandle;

	/**
	 *		异步批量修复进度/结果回调信息
	 *	每次触发 RepairAllProgressCallback 时透传给调用方的数据。
	 */
	struct RepairAllProgressInfo
	{
		double								progress;				//当前进度 [0, 1]; 1.0 表示全部阶段完成
		const char*							description;			//阶段描述/完成原因等，仅在本次回调期间有效
		MeshDetectStage						currentStage;			//当前修复阶段序号 (1..9), 与 MeshDefectType 一一对应
		int									totalStages;			//总阶段数 (固定为 9)
		const Model*						model;					//当前修复结果模型(由任务内部持有); 进度更新时为已执行阶段的累积修复结果; 任务结束时为最终修复结果; 无数据时为 nullptr
		int									pointsCount;			//上一次 detectAllDefectsAsync 汇总的累计缺陷关键点总数(所有阶段)
		int									edgesCount;				//上一次 detectAllDefectsAsync 汇总的累计缺陷关键边总数(所有阶段)
		int									facesCount;				//上一次 detectAllDefectsAsync 汇总的累计缺陷关键面总数(所有阶段)
		int									repairedDefectsCount;	//已执行修复阶段累计消除的缺陷条目数(按阶段前后 detect 结果差计算)
		int									remainingDefectsCount;	//剩余未修复的缺陷条目数(按上一次 detectAllDefectsAsync 汇总总数扣除已修复数)
		void*								userData;				//注册异步任务时透传的用户数据
	};

	/**
	 *		异步批量修复进度/完成回调
	 *	进度上报与任务完成共用同一个回调。
	 *	每次阶段开始、阶段结束、最终收尾均会触发回调。
	 *@info	回调信息, 包含当前修复结果模型、修复进度、累计修复数与剩余缺陷数
	 *@return	返回 true 继续执行; 返回 false 请求取消任务
	 *
	 *说明:
	 *		回调在内部工作线程上触发, 实现需保证线程安全。
	 *		任务结束时会触发最后一次回调: 成功时 progress == 1.0, description 为 "批量修复完成";
	 *		取消或失败时 progress < 1.0, description 说明原因; 最终状态可通过 waitRepairAll 获取。
	 *		info.description 字符串仅在本次回调调用期间有效, 不得缓存;
	 *		info.model 指针在任务释放(releaseRepairAllTask)前持续有效, 需在释放前读取或拷贝。
	 */
	typedef bool (*RepairAllProgressCallback)(const RepairAllProgressInfo& info);

	/**
	 *		启动异步批量缺陷修复
	 *	依次对全部 9 种 MeshDefectType 调用 repairXxx, 每个阶段前先 detect 获取缺陷计数,
	 *	修复后再 detect 复查剩余缺陷数, 通过回调上报修复进度与累计修复数量。
	 *		修复结果模型通过回调 info.model 交付, 不再以 OUT 参数返回。
	 *@model		输入模型, 函数内部会拷贝一份, 调用返回后即可释放
	 *@options		修复参数
	 *@callback		进度/完成回调, 可为 nullptr(不上报); 通过 info.model 可读取当前(尚未完成)的修复结果, 任务结束时为最终结果
	 *@userData		透传给回调的用户数据
	 *@return		成功返回非空任务句柄; 输入在启动前即判定无效(如空模型、参数非法)时返回 nullptr,
	 *				此时不会触发任何回调。返回非空句柄后, 调用方最终需调用 releaseRepairAllTask 释放。
	 *
	 *说明:
	 *		修复结果模型由任务内部持有, 在 releaseRepairAllTask 之前有效; 需在回调或 waitRepairAll 返回后、释放前读取。
	 */
	DLL_API RepairAllTaskHandle repairAllDefectsAsync(const Model& model
		, const MeshRepairOptions& options
		, RepairAllProgressCallback callback
		, void* userData);

	/**
	 *		请求取消异步批量修复任务
	 *@task	任务句柄, 可为 nullptr(安全忽略)
	 *
	 *说明:
	 *		设置取消标志后立即返回, 不阻塞等待。工作线程在下一个安全点(阶段切换时)
	 *		检测到取消后会尽快结束, 保留已完成阶段的修复结果。
	 *		回调仍会触发最后一次(description 说明取消), 最终状态可通过 waitRepairAll 获取。
	 *		对已完成的任务调用安全无效。
	 */
	DLL_API void cancelRepairAll(RepairAllTaskHandle task);

	/**
	 *		阻塞等待异步批量修复任务完成
	 *@task	任务句柄, 可为 nullptr(直接返回 Ok)
	 *@return	任务最终状态; task 为 nullptr 时返回 Ok
	 *
	 *说明:
	 *		可在任意线程调用。若已调用 cancelRepairAll, 将等到任务实际结束并返回 Cancelled。
	 *		返回后任务已结束, 最终结果模型通过回调 info.model 交付(在 releaseRepairAllTask 前有效)。
	 */
	DLL_API SolidCoreStatus waitRepairAll(RepairAllTaskHandle task);

	/**
	 *		释放异步批量修复任务
	 *@task	任务句柄, 可为 nullptr(安全忽略)
	 *
	 *说明:
	 *		若任务尚未完成, 内部会先取消并等待其结束, 再释放资源。
	 *		调用后 task 失效, 不可再用于 cancelRepairAll / waitRepairAll。
	 *		在回调结束之后调用不会等待, 直接释放。
	 */
	DLL_API void releaseRepairAllTask(RepairAllTaskHandle task);
}

#endif // JH_SOLID_CORE_REPAIR_H
