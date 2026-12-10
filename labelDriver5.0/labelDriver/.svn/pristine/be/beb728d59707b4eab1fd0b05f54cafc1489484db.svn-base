// ./about/About.cpp : 实现文件
//
#include "progressBar.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include "labelDeviceBase.hpp"

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(ProgressBar, LabelUiBase)
END_OSS_MESSAGE_MAP()

ProgressBar::ProgressBar(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_bar = new QProgressBar(this);

	qRegisterMetaType<OssJson>("OssJson");

	connect(this, SIGNAL(ProgressSignal(OssJson)), this, SLOT(OnProgress(OssJson)), Qt::ConnectionType::QueuedConnection);
}

ProgressBar::~ProgressBar()
{
	//不能删除
	//m_bar
}


/**
	 *      初始化实例的方法
	 */
bool ProgressBar::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	m_bar->setMinimum(0);
	m_bar->setMaximum(100);
	m_bar->setValue(0);
	m_bar->setFormat(initJson["initText"].asCString());
	m_bar->setOrientation(Qt::Horizontal);  // 水平方向  
	m_bar->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);  // 对齐方式  
	m_bar->setStyleSheet(R"(
				QProgressBar{
					border:1px solid #aaa;
					border-radius:4px;
					height:16px;
					text-align:center;
				}
				QProgressBar::chunk{
					background-color:#2590eb;
					border-radius:3px;
				}
				)");

	int upperLevel = initJson["upperLevel"].asInt();
	if (upperLevel < 1)
	{
		upperLevel = 1;
	}
	// 默认注册到上一级（upperLevel=1，接口缺省值）
	RegistListenData(LD_PROGRESS_INFO, (DeviceReportFun)&ProgressBar::OnProgressInfoReport, upperLevel);

	return true;
}

/**
*      逆初始化方法
*/
bool ProgressBar::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      开始主线程
	*/
bool ProgressBar::DeviceStart()
{
	if (!LabelUiBase::DeviceStart())
	{
		return false;
	}

	return true;
}

/**
 *      停止主线程
*/
bool ProgressBar::DeviceStop()
{
	if (!LabelUiBase::DeviceStop())
	{
		return false;
	}

	return true;
}

/**
	 *      窗口改变尺寸
	 */
void ProgressBar::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();

	if (m_bar)
	{
		m_bar->move(0, 0);
		m_bar->resize(cx, cy);
	}
}

ReportManageHandleType ProgressBar::OnProgressInfoReport(LdDataType tDataType, OssJson& jsonReportData)
{
	emit ProgressSignal(jsonReportData);
	return ReportManage_Ok;
}

void ProgressBar::OnProgress(OssJson progressInfo)
{
	OssJson& deviceId = progressInfo["deviceId"];
	OssJson& msg = progressInfo["msg"];

	double progress = msg["progress"].asDouble();
	if (progress >= 0.0)
	{
		m_bar->setValue(progress);
	}
	
	OssString str;
	str.Format("%s:%.1f", msg["text"].asCString(), progress);
	m_bar->setFormat(str.GetBuffer(0));
}


static OssVersion g_version={
	"V5.0.0.0",
	"progressBar",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create progressBar ui driver wmissing 2026.11.21\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(ProgressBar)

