// ./about/About.cpp : 实现文件
//
#include "fileScan.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include <QFileDialog>
#include "labelDeviceBase.hpp"

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(FileScan, LabelUiBase)
END_OSS_MESSAGE_MAP()

FileScan::FileScan(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_scanBtn = new QPushButton(this);

	QObject::connect(m_scanBtn, SIGNAL(clicked()), this, SLOT(OnScanFile()));
}

FileScan::~FileScan()
{
	//不能删除
	//m_scanBtn
}


/**
	 *      初始化实例的方法
	 */
bool FileScan::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	char acText[100];
	OssGetProfileByJson(initJson, "text", "浏览...", acText, sizeof(acText));
	m_scanBtn->setText(acText);

	OssGetProfileByJson(initJson, "title", "打开文件", acText, sizeof(acText));
	m_title = acText;

	OssGetProfileByJson(initJson, "defaultDir", "./", acText, sizeof(acText));
	m_defaultDir = acText;

	OssGetProfileByJson(initJson, "filter", "All Files (*)", acText, sizeof(acText));
	m_filter = acText;
	return true;
}

/**
*      逆初始化方法
*/
bool FileScan::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      开始主线程
	*/
bool FileScan::DeviceStart()
{
	if (!LabelUiBase::DeviceStart())
	{
		return false;
	}

	m_toDevice = GetDeviceById(m_property["to"].asCString());
	if (m_toDevice == nullptr)
	{
		WriteLog("toDevice is nullptr:%s\n",m_property["to"].asCString());
	}

	return true;
}

/**
 *      停止主线程
*/
bool FileScan::DeviceStop()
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
void FileScan::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();
	
	if (m_scanBtn)
	{
		m_scanBtn->move(0, 0);
		m_scanBtn->resize(cx, cy);
	}
}

/**
	 *		浏览文件
	 */
void FileScan::OnScanFile()
{
	QString fileName = QFileDialog::getOpenFileName(this, m_title,
		m_defaultDir,
		m_filter);
	if (fileName.isEmpty()) 
	{
		WriteLog("没有选择文件\n");
		return;
	}

	if (m_toDevice == nullptr)
	{
		WriteLog("缺少目标，消息无法转发:%s\n", fileName.toStdString().c_str());
		return;
	}

	m_toDevice->SendCommand(m_property["toMsg"].asCString(), (WParam)fileName.toStdString().c_str(), (LParam)m_property["lparam"].asCString());
}

static OssVersion g_version={
	"V5.0.0.0",
	"fileScan",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create fileScan ui driver wmissing 2024.11.13\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(FileScan)

