#include "show3DUi.h"
#include "model3DWidget.h"

#include "JHSolidCoreDef.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QMetaObject>
#include <QThread>

BEGIN_OSS_MESSAGE_MAP(Show3DUi, LabelUiBase)
	OSS_COMMAND("clearAllModel", Show3DUi::OnClearAllModel)
	OSS_COMMAND("showModelByFilePath", Show3DUi::OnShowModelByFilePath)
	OSS_COMMAND("showSegmentByFilePath", Show3DUi::OnShowSegmentByFilePath)
	OSS_COMMAND("showEdge", Show3DUi::OnShowEdge)
	OSS_COMMAND("showInfo", Show3DUi::OnShowInfo)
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

	// 加载默认模型
	char modelPath[1024] = { 0 };
	OssGetProfileByJson(initJson, "model", "./testData/model.stl", modelPath, sizeof(modelPath));
	QString resolvedModel = resolvePath(QString::fromUtf8(modelPath));
	QString errMsg;
	if (!m_view->loadModel(resolvedModel, &errMsg))
	{
		WriteLog("3DShow load model failed:%s,%s\n", resolvedModel.toUtf8().constData(), errMsg.toUtf8().constData());
	}

	// 加载线段与点（内/外轮廓）
	const char* segmentKeys[] = { "segmentInner", "segmentOuter" };
	for (int i = 0; i < 2; ++i)
	{
		char segmentPath[1024] = { 0 };
		OssGetProfileByJson(initJson, segmentKeys[i], "", segmentPath, sizeof(segmentPath));
		if (segmentPath[0] == '\0')
		{
			continue;
		}
		QString resolvedSegment = resolvePath(QString::fromUtf8(segmentPath));
		if (!m_view->appendSegments(resolvedSegment, &errMsg))
		{
			WriteLog("3DShow load segments failed:%s,%s\n", resolvedSegment.toUtf8().constData(), errMsg.toUtf8().constData());
		}
	}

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

	//先复制路径，避免跨线程后指针失效
	QString path = resolvePath(QString::fromUtf8(filePath));

	//消息可能来自非 UI 线程，转到 UI 线程执行
	QMetaObject::invokeMethod(this, [this, path]()
	{
		if (m_view == nullptr)
		{
			return;
		}

		QString errMsg;
		if (!m_view->loadModel(path, &errMsg))
		{
			WriteLog("3DShow showModelByFilePath failed:%s,%s\n",
				path.toUtf8().constData(), errMsg.toUtf8().constData());
		}
	}, Qt::QueuedConnection);

	return MSG_OK;
}

/**
*      按文件路径添加线段模型
*/
int Show3DUi::OnShowSegmentByFilePath(WParam wParam, LParam lParam)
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

	//先复制路径，避免跨线程后指针失效
	QString path = resolvePath(QString::fromUtf8(filePath));

	//消息可能来自非 UI 线程，转到 UI 线程执行
	QMetaObject::invokeMethod(this, [this, path]()
	{
		if (m_view == nullptr)
		{
			return;
		}

		QString errMsg;
		if (!m_view->appendSegments(path, &errMsg))
		{
			WriteLog("3DShow showSegmentByFilePath failed:%s,%s\n",
				path.toUtf8().constData(), errMsg.toUtf8().constData());
		}
	}, Qt::QueuedConnection);

	return MSG_OK;
}

/**
*      显示/隐藏模型边线
*/
int Show3DUi::OnShowEdge(WParam wParam, LParam lParam)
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
int Show3DUi::OnShowInfo(WParam wParam, LParam lParam)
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
		m_view->getModel(model->triangles, model->segments, model->points);
	}
	else
	{
		QMetaObject::invokeMethod(this, [this, model]()
		{
			if (m_view)
			{
				m_view->getModel(model->triangles, model->segments, model->points);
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
	std::vector<ld::Triangle3D> triangles = model->triangles;
	std::vector<ld::LineSegment> segments = model->segments;
	std::vector<ld::Point3D> points = model->points;

	//消息可能来自非 UI 线程，转到 UI 线程执行
	QMetaObject::invokeMethod(this, [this, triangles, segments, points]()
	{
		if (m_view)
		{
			m_view->setModel(triangles, segments, points);
		}
	}, Qt::QueuedConnection);

	return MSG_OK;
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
