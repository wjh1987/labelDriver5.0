#include "show3DUi.h"
#include "model3DWidget.h"
#include <QCoreApplication>
#include <QFileInfo>
#include <QMetaObject>
#include <QSignalBlocker>
#include <QStringList>
#include <QThread>
#include <vector>

BEGIN_OSS_MESSAGE_MAP(Show3DUi, LabelUiBase)
	OSS_COMMAND("clearAllModel", Show3DUi::OnClearAllModel)
	OSS_COMMAND("resetToHome", Show3DUi::OnResetToHome)
	OSS_COMMAND("showModelByFilePath", Show3DUi::OnShowModelByFilePath)
	OSS_COMMAND("setShowEdge", Show3DUi::OnSetShowEdge)
	OSS_COMMAND("setShowInfo", Show3DUi::OnSetShowInfo)
	OSS_COMMAND("saveAllModel", Show3DUi::OnSaveAllModel)

	OSS_COMMAND("showProject", Show3DUi::OnShowProject)
	OSS_COMMAND("setProject", Show3DUi::OnSetProject)
	OSS_COMMAND("getProject", Show3DUi::OnGetProject)
	OSS_COMMAND("getModel", Show3DUi::OnGetModel)
	OSS_COMMAND("showModel", Show3DUi::OnShowModel)
	
	
END_OSS_MESSAGE_MAP()

namespace
{
	/**
	 * 解析资源路径：
	 * 绝对路径直接返回；相对路径优先按当前工作目录查找，
	 * 找不到时按可执行程序目录（运行目录）查找。
	 */
	QString resolvePath(const QString& path)
	{
		if (path.isEmpty())
		{
			return path;
		}

		QFileInfo info(path);
		if (info.isAbsolute())
		{
			return path;
		}

		if (QFileInfo::exists(path))
		{
			return path;
		}

		QString appRelative = QCoreApplication::applicationDirPath() + "/" + path;
		if (QFileInfo::exists(appRelative))
		{
			return appRelative;
		}

		return path;
	}
}

Show3DUi::Show3DUi(QWidget* parentWidget, LabelDeviceBase* pParentDevice)
	: LabelUiBase(parentWidget, pParentDevice)
{
	//将本 UI 驱动传给显示控件，用于双击选中后通过 DeviceReport 上报数据
	m_view = new Model3DWidget(this, this);
	m_view->setGeometry(0, 0, width(), height());

	//分组变化时向 cfg 配置的目标设备发通知
	connect(m_view, &Model3DWidget::groupsChanged, this, &Show3DUi::notifyGroupChange);
}

Show3DUi::~Show3DUi()
{
	//m_view 创建时已指定 this 为父对象，由 QWidget 父子机制统一销毁。
	//这里不能提前 delete，否则会在父窗口销毁过程中触发 QOpenGLWidget 的异常清理。
	m_view = nullptr;
}

/**
 *      初始化实例的方法
 */
bool Show3DUi::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	// 加载默认模型（顶级分组），记录其 ID 作为后续线段分组的父分组，形成层级
	char modelPath[1024] = { 0 };
	OssGetProfileByJson(initJson, "model", "", modelPath, sizeof(modelPath));
	QString resolvedModel = resolvePath(QString::fromUtf8(modelPath));
	QString errMsg;
	int modelGroupId = 0;
	if (!m_view->loadStlModel(resolvedModel, &errMsg, 0, &modelGroupId))
	{
		WriteLog("3DShow load model failed:%s,%s\n", resolvedModel.toUtf8().constData(), errMsg.toUtf8().constData());
	}

	//拖拽开关：只有 cfg 的 drag 为 true 时才允许把文件拖到视图上显示
	const char* pcDrag = initJson["drag"].asCString();
	const QString dragText = (pcDrag != nullptr) ? QString::fromUtf8(pcDrag).trimmed().toLower() : QString();
	bool dragEnabled = (dragText == "true" || dragText == "1");
	if (dragText.isEmpty() && !initJson["drag"].IsNull())
	{
		//属性可能是布尔类型而不是字符串
		dragEnabled = initJson["drag"].asBool();
	}
	m_view->setDragEnabled(dragEnabled);

	return true;
}

/**
*      逆初始化方法
*/
bool Show3DUi::DeviceDeinit()
{
	if (m_view)
	{
		m_view->clearAll();
	}
	return LabelUiBase::DeviceDeinit();
}

/**
*      窗口改变尺寸
*/
void Show3DUi::resizeEvent(QResizeEvent* event)
{
	LabelUiBase::resizeEvent(event);
	if (m_view)
	{
		m_view->setGeometry(0, 0, width(), height());
	}
}

/**
*      清除全部模型
*/
int Show3DUi::OnClearAllModel(WParam wParam, LParam lParam)
{
	if (m_view == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	//消息可能来自非 UI 线程，转到 UI 线程执行
	QMetaObject::invokeMethod(this, [this]()
	{
		if (m_view)
		{
			m_view->clearAll();
		}
	}, Qt::QueuedConnection);

	return MSG_OK;
}

/**
*      按文件路径显示模型
*/
/**
*      恢复到初始视角
*/
int Show3DUi::OnResetToHome(WParam wParam, LParam lParam)
{
	if (m_view == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	//消息可能来自非 UI 线程，转到 UI 线程执行
	QMetaObject::invokeMethod(this, [this]()
	{
		if (m_view)
		{
			m_view->resetView();
		}
	}, Qt::QueuedConnection);

	return MSG_OK;
}

int Show3DUi::OnShowModelByFilePath(WParam wParam, LParam lParam)
{
	if (m_view == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	const char* filePath = (const char*)wParam;
	if (filePath == nullptr || filePath[0] == '\0')
	{
		return MSG_EXECUTE_ERROR;
	}

	//lparam 为 Json 对象（fileScan 的 lparam 属性，或调用方直接构造的 OssJson 指针）：
	//  clearAllModel 为 true 时先清除已显示的模型；
	//  parentId / beforeId 指定新分组的挂载位置（合并自原 addGroupByFile，0 或缺省表示顶级追加）
	bool clearAllModel = false;
	int parentId = 0;
	int beforeId = 0;
	OssJson* param = (OssJson*)lParam;
	if (param != nullptr)
	{
		OssJson& clearJson = (*param)["clearAllModel"];
		if (!clearJson.IsNull())
		{
			clearAllModel = clearJson.asBool();
		}
		OssJson& parentJson = (*param)["parentId"];
		if (!parentJson.IsNull())
		{
			parentId = parentJson.asInt();
		}
		OssJson& beforeJson = (*param)["beforeId"];
		if (!beforeJson.IsNull())
		{
			beforeId = beforeJson.asInt();
		}
	}

	//先复制路径，避免跨线程后指针失效
	QString path = resolvePath(QString::fromUtf8(filePath));
	const QString suffix = QFileInfo(path).suffix().toLower();
	if (suffix != "stl" && suffix != "ply")
	{
		return MSG_PARAM_ERROR;
	}

	//消息可能来自非 UI 线程，转到 UI 线程执行
	QMetaObject::invokeMethod(this, [this, path, suffix, clearAllModel, parentId, beforeId]()
	{
		if (m_view == nullptr)
		{
			return;
		}

		if (clearAllModel)
		{
			m_view->clearAll();
		}

		QString errMsg;
		int groupId = 0;
		//加载为新分组，挂到 parentId 指定的父分组下（0 为顶级）
		const bool loadOk = (suffix == "ply")
			? m_view->loadPlyModel(path, &errMsg, parentId, &groupId)
			: m_view->loadStlModel(path, &errMsg, parentId, &groupId);
		if (!loadOk)
		{
			WriteLog("3DShow showModelByFilePath failed:%s,%s\n",
				path.toUtf8().constData(), errMsg.toUtf8().constData());
			return;
		}

		//按落点位置插到同级指定节点之前（beforeId 为 0 时追加到该级最后，无需移动）
		if (groupId > 0 && beforeId > 0)
		{
			m_view->moveGroup(groupId, parentId, beforeId);
		}

		//分组结构发生变化，通知分组属性模块刷新
		notifyGroupChange();
	}, Qt::QueuedConnection);

	return MSG_OK;
}

/**
*      保存全部模型：WParam 为保存目录，按各组名称导出（三角面 stl，线段/点 ply）
*/
int Show3DUi::OnSaveAllModel(WParam wParam, LParam lParam)
{
	if (m_view == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	const char* pcDir = (const char*)wParam;
	if (pcDir == nullptr || pcDir[0] == '\0')
	{
		return MSG_PARAM_ERROR;
	}
	const QString dir = resolvePath(QString::fromUtf8(pcDir));

	int savedCount = 0;
	QString errMsg;
	auto apply = [this, &dir, &savedCount, &errMsg]()
	{
		if (m_view != nullptr)
		{
			savedCount = m_view->saveAllGroups(dir, &errMsg);
		}
	};

	if (QThread::currentThread() == thread())
	{
		apply();
	}
	else
	{
		QMetaObject::invokeMethod(this, apply, Qt::BlockingQueuedConnection);
	}

	if (savedCount <= 0)
	{
		WriteLog("3DShow saveAllModel failed:%s,%s\n"
			, dir.toUtf8().constData(), errMsg.toUtf8().constData());
		return MSG_EXECUTE_ERROR;
	}
	WriteLog("3DShow saveAllModel ok:%s,file count=%d\n", dir.toUtf8().constData(), savedCount);
	return MSG_OK;
}

/**
*      显示/隐藏模型边线
*/
int Show3DUi::OnSetShowEdge(WParam wParam, LParam lParam)
{
	if (m_view == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	//wparam：1 显示边线，0 隐藏边线
	bool show = (wParam != 0);

	//消息可能来自非 UI 线程，转到 UI 线程执行
	QMetaObject::invokeMethod(this, [this, show]()
	{
		if (m_view)
		{
			m_view->setShowModelEdges(show);
		}
	}, Qt::QueuedConnection);

	return MSG_OK;
}

/**
*      显示/隐藏鼠标单击选中的点/面片信息
*/
int Show3DUi::OnSetShowInfo(WParam wParam, LParam lParam)
{
	if (m_view == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	//wparam：1 显示选中信息，0 隐藏
	bool show = (wParam != 0);

	//消息可能来自非 UI 线程，转到 UI 线程执行
	QMetaObject::invokeMethod(this, [this, show]()
	{
		if (m_view)
		{
			m_view->setShowInfo(show);
		}
	}, Qt::QueuedConnection);

	return MSG_OK;
}

/**
*      获取当前界面中显示的所有模型数据
*/
int Show3DUi::OnGetModel(WParam wParam, LParam lParam)
{
	JH::Model* model = static_cast<JH::Model*>(wParam);
	if (m_view == nullptr || model == nullptr)
	{
		return MSG_PARAM_ERROR;
	}

	//清空后填入当前显示的三角面、线段与点
	model->triangles.clear();
	model->segments.clear();
	model->points.clear();

	//模型数据在 UI 线程维护，消息可能来自非 UI 线程
	if (QThread::currentThread() == thread())
	{
		m_view->getModel(*model);
	}
	else
	{
		QMetaObject::invokeMethod(this, [this, model]()
		{
			if (m_view)
			{
				m_view->getModel(*model);
			}
		}, Qt::BlockingQueuedConnection);
	}

	return MSG_OK;
}

/**
*      直接显示模型数据(不经过文件)
*/
int Show3DUi::OnShowModel(WParam wParam, LParam lParam)
{
	const JH::Model* model = static_cast<const JH::Model*>(wParam);
	if (m_view == nullptr || model == nullptr)
	{
		return MSG_PARAM_ERROR;
	}

	//先复制数据，避免跨线程后指针失效
	JH::Model copyModel(*model);

	//消息可能来自非 UI 线程，转到 UI 线程执行
	QMetaObject::invokeMethod(this, [this, copyModel]()
	{
		if (m_view)
		{
			m_view->setModel(copyModel);
		}
	}, Qt::QueuedConnection);

	return MSG_OK;
}

/**
 *      启动后开启分组变更通知（避免 DeviceInit 加载默认模型阶段误发通知）
 */
bool Show3DUi::DeviceStart()
{
	if (!LabelUiBase::DeviceStart())
	{
		return false;
	}
	m_notifyEnabled = true;
	return true;
}

/**
 *      设置/移除分组（工程级分组编辑）
 *      WParam 为 OssJson 对象地址（已解析，不再二次解析字符串）；
 *      key 为动作名称，value 为该动作的参数数组，一次可处理多个分组：
 *        {
 *          "set": [
 *            { "id":int,            //必填：待设置的分组
 *              "name":string,       //可选：分组名称
 *              "visible":bool,      //可选：显示/隐藏
 *              "showEdge":bool,     //可选：边线显示
 *              "parentId":int,      //可选：新父分组（0 为顶级）
 *              "beforeId":int },    //可选：插到该同级分组之前（0 为末尾）
 *            ...
 *          ],
 *          "remove": [ { "id":int }, ... ]   //待移除的分组（连同其子分组）
 *        }
 *      全部动作应用完成后只发一次分组变更通知。
 */
int Show3DUi::OnSetProject(WParam wParam, LParam lParam)
{
	if (m_view == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	OssJson* pReq = static_cast<OssJson*>(wParam);
	if (pReq == nullptr)
	{
		return MSG_PARAM_ERROR;
	}

	//单个设置动作的参数
	struct GroupSetOp
	{
		int id = 0;
		bool hasName = false;
		QString name;
		bool hasVisible = false;
		bool visible = false;
		bool hasShowEdge = false;
		bool showEdge = false;
		bool hasParentId = false;
		int parentId = -1;
		bool hasBeforeId = false;
		int beforeId = 0;
	};

	std::vector<GroupSetOp> setOps;
	std::vector<int> removeIds;

	//解析 set 动作：每个元素描述一个分组要修改的属性
	const OssJson& setList = (*pReq)["set"];
	if (setList.ValueType() == JSON_ARRAY_VAL)
	{
		for (int i = 0; i < setList.Size(); ++i)
		{
			const OssJson& item = setList[i];
			if (item.ValueType() != JSON_OBJ_VAL)
			{
				continue;
			}
			GroupSetOp op;
			op.id = item["id"].IsNull() ? 0 : item["id"].asInt();
			if (op.id <= 0)
			{
				continue;
			}
			//字段不存在时 asCString() 返回空串而不是 nullptr，必须先用 IsNull 判断，
			//否则不含 name 的操作会把组名清空
			op.hasName = !item["name"].IsNull();
			if (op.hasName)
			{
				const char* pcName = item["name"].asCString();
				op.name = (pcName != nullptr) ? QString::fromUtf8(pcName) : QString();
			}
			op.hasVisible = !item["visible"].IsNull();
			op.visible = op.hasVisible ? item["visible"].asBool() : false;
			op.hasShowEdge = !item["showEdge"].IsNull();
			op.showEdge = op.hasShowEdge ? item["showEdge"].asBool() : false;
			op.hasParentId = !item["parentId"].IsNull();
			op.parentId = op.hasParentId ? item["parentId"].asInt() : -1;
			op.hasBeforeId = !item["beforeId"].IsNull();
			op.beforeId = op.hasBeforeId ? item["beforeId"].asInt() : 0;
			setOps.push_back(op);
		}
	}

	//解析 remove 动作：每个元素描述一个待移除的分组
	const OssJson& removeList = (*pReq)["remove"];
	if (removeList.ValueType() == JSON_ARRAY_VAL)
	{
		for (int i = 0; i < removeList.Size(); ++i)
		{
			const int removeId = removeList[i]["id"].asInt();
			if (removeId > 0)
			{
				removeIds.push_back(removeId);
			}
		}
	}

	if (setOps.empty() && removeIds.empty())
	{
		return MSG_PARAM_ERROR;
	}

	bool applyOk = false;
	auto apply = [this, &setOps, &removeIds, &applyOk]()
	{
		if (m_view == nullptr)
		{
			return;
		}

		//抑制中间的 groupsChanged 信号，全部动作应用完成后统一通知一次
		bool anyOk = false;
		{
			QSignalBlocker blocker(m_view);
			for (const GroupSetOp& op : setOps)
			{
				const bool* vp = op.hasVisible ? &op.visible : nullptr;
				const bool* ep = op.hasShowEdge ? &op.showEdge : nullptr;
				const QString* np = op.hasName ? &op.name : nullptr;
				if (op.hasParentId || op.hasBeforeId)
				{
					//移动分组：可同时修改属性，再按新父分组与同级顺序移动整个子树
					if (vp != nullptr || ep != nullptr || np != nullptr)
					{
						m_view->setGroupAttribute(op.id, vp, ep, nullptr, np);
					}
					if (m_view->moveGroup(op.id, op.parentId, op.beforeId))
					{
						anyOk = true;
					}
				}
				else if (m_view->setGroupAttribute(op.id, vp, ep, nullptr, np))
				{
					anyOk = true;
				}
			}
			for (int removeId : removeIds)
			{
				if (m_view->removeGroup(removeId))
				{
					anyOk = true;
				}
			}
		}
		applyOk = anyOk;
		if (anyOk)
		{
			notifyGroupChange();
		}
	};

	//分组数据在 UI 线程维护，消息可能来自非 UI 线程
	if (QThread::currentThread() == thread())
	{
		apply();
	}
	else
	{
		QMetaObject::invokeMethod(this, apply, Qt::BlockingQueuedConnection);
	}

	return applyOk ? MSG_OK : MSG_PARAM_ERROR;
}

/**
 *      显示新工程：WParam 为 OssJson 对象地址（已解析，不再二次解析字符串）
 *      清空当前场景后按工程中的层级重新加载模型文件
 */
int Show3DUi::OnShowProject(WParam wparam, LParam lparam)
{
	OssJson* project = static_cast<OssJson*>(wparam);
	if (project == nullptr || m_view == nullptr)
	{
		return MSG_PARAM_ERROR;
	}

	//兼容直接传入分组数组或 {"groups":[...]} 两种对象
	OssJson& groupsJson = (*project)["groups"];
	const OssJson& groups = (groupsJson.ValueType() == JSON_ARRAY_VAL) ? groupsJson : *project;
	if (groups.ValueType() != JSON_ARRAY_VAL)
	{
		return MSG_PARAM_ERROR;
	}

	bool applyOk = false;
	auto apply = [this, &groups, &applyOk]()
	{
		if (m_view == nullptr)
		{
			return;
		}
		//新工程替换当前场景
		m_view->clearAll();
		applyOk = loadProjectGroups(groups, 0);
	};

	if (QThread::currentThread() == thread())
	{
		apply();
	}
	else
	{
		QMetaObject::invokeMethod(this, apply, Qt::BlockingQueuedConnection);
	}

	notifyGroupChange();
	return applyOk ? MSG_OK : MSG_PARAM_ERROR;
}

/**
 *      按工程分组数组递归加载：有来源文件的分组创建模型分组，并恢复名称/显示/边线
 */
bool Show3DUi::loadProjectGroups(const OssJson& groups, int parentId)
{
	if (groups.ValueType() != JSON_ARRAY_VAL || m_view == nullptr)
	{
		return false;
	}

	bool anyLoaded = false;
	const int count = groups.Size();
	for (int i = 0; i < count; ++i)
	{
		const OssJson& group = groups[i];
		if (group.ValueType() != JSON_OBJ_VAL)
		{
			continue;
		}

		const char* pcPath = group["path"].IsNull() ? nullptr : group["path"].asCString();
		const char* pcName = group["name"].IsNull() ? nullptr : group["name"].asCString();
		const bool visible = group["visible"].IsNull() ? true : group["visible"].asBool();
		const bool showEdge = group["showEdge"].IsNull() ? false : group["showEdge"].asBool();

		//没有来源文件的分组（例如通过接口推送的数据）无法从工程恢复几何，只跳过该级
		int newGroupId = 0;
		bool loaded = false;
		if (pcPath != nullptr && pcPath[0] != '\0')
		{
			const QString filePath = resolvePath(QString::fromUtf8(pcPath));
			const QString suffix = QFileInfo(filePath).suffix().toLower();
			QString errMsg;
			if (suffix == "stl")
			{
				loaded = m_view->loadStlModel(filePath, &errMsg, parentId, &newGroupId);
			}
			else if (suffix == "ply")
			{
				loaded = m_view->loadPlyModel(filePath, &errMsg, parentId, &newGroupId);
			}
			if (!loaded)
			{
				WriteLog("showProject load failed:%s,%s\n"
					, filePath.toUtf8().constData(), errMsg.toUtf8().constData());
			}
		}

		//恢复名称与显示状态
		if (loaded && newGroupId > 0)
		{
			QString name = (pcName != nullptr && pcName[0] != '\0')
				? QString::fromUtf8(pcName) : QString("组 %1").arg(newGroupId);
			m_view->setGroupAttribute(newGroupId, &visible, &showEdge, nullptr, &name);
			anyLoaded = true;
		}

		//子分组挂到刚创建的分组下；该级未加载成功时挂到当前父级
		const OssJson& children = group["children"];
		if (children.ValueType() == JSON_ARRAY_VAL)
		{
			const int childParent = (loaded && newGroupId > 0) ? newGroupId : parentId;
			if (loadProjectGroups(children, childParent))
			{
				anyLoaded = true;
			}
		}
	}
	return anyLoaded;
}

/**
 *      获取当前所有分组信息
 *      WParam 为 OssJson 对象地址，写入 { "groups": [ {id,visible,showEdge}, ... ] }
 */
int Show3DUi::OnGetProject(WParam wParam, LParam lParam)
{
	OssJson* out = static_cast<OssJson*>(wParam);
	if (m_view == nullptr || out == nullptr)
	{
		return MSG_PARAM_ERROR;
	}

	auto fill = [this, out]()
	{
		if (m_view != nullptr)
		{
			m_view->getProjectInfo(*out);
		}
	};

	if (QThread::currentThread() == thread())
	{
		fill();
	}
	else
	{
		QMetaObject::invokeMethod(this, fill, Qt::BlockingQueuedConnection);
	}

	return MSG_OK;
}

/**
 *      分组信息变更时，向 cfg 配置的目标设备(groupChangeTo) / 命令(groupChangeToMsg)
 *      发送通知，WParam 为分组信息 OssJson 对象地址（格式同 getProject 输出）
 */
void Show3DUi::notifyGroupChange()
{
	if (!m_notifyEnabled || m_view == nullptr)
	{
		return;
	}

	const char* toId = m_property["groupChangeTo"].asCString();
	const char* toMsg = m_property["groupChangeToMsg"].asCString();
	if (toId == nullptr || toId[0] == '\0' || toMsg == nullptr || toMsg[0] == '\0')
	{
		//未配置通知目标，静默跳过
		return;
	}

	LabelDeviceBase* target = GetDeviceById(toId);
	if (target == nullptr)
	{
		WriteLog("缺少目标，分组变更通知无法转发:%s\n", toId);
		return;
	}

	//直接以 OssJson 对象地址传递，接收方无需再解析字符串
	OssJson info;
	m_view->getProjectInfo(info);
	target->SendCommand(toMsg, (WParam)&info, 0);
}

static OssVersion g_version = {
	"V5.0.0.0",
	"show3D",
	"wjh",
	__DATE__ " " __TIME__,
	"create 3D show ui driver.wjh 2026.12.6\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(Show3DUi)
