#include "logFile.h"
#include <ossThread.h>
#include <ossTime.h>
#include <json/ossJson.h>
#include <ossDir.h>
#include <OssList.h>
#include <ossString.h>


BEGIN_OSS_MESSAGE_MAP(LogFile, LabelDeviceBase)
	OSS_REQUEST_COMMAND("getLogMsg",OnGetLogMsg)
END_OSS_MESSAGE_MAP()

LogFile::LogFile(LabelDeviceBase* pParent)
	:LabelDeviceBase(pParent)
	,m_hFileHandle(NULL)
	,m_iFileIndex(0)
	,m_iCurrSize(0)
{
}

LogFile::~LogFile(void)
{
	if (m_hFileHandle)
	{
		const char* exitFlag = "exit logFile\n";
		OssWriteFile(m_hFileHandle, exitFlag,strlen(exitFlag));//写入文件
		OssCloseFile(m_hFileHandle);
		m_hFileHandle = NULL;
	}
}

bool LogFile::DeviceInit(OssJson& initJson)
{
	if (!LabelDeviceBase::DeviceInit(initJson))
	{
		return false;
	}

	//初始化日志文件
	InitLogMaster(initJson);

	//注册到顶级(upperLevel取较大值)，以便接收整棵设备树的日志
	RegistListenData(LD_LOG, (DeviceReportFun)&LogFile::OnDeviceLogInfoReport, 9999);

	return true;
}

bool LogFile::DeviceDeinit()
{
	RevokeListenData(LD_LOG, (DeviceReportFun)&LogFile::OnDeviceLogInfoReport);

	return LabelDeviceBase::DeviceDeinit();
}

bool LogFile::DeviceStart()
{
	return LabelDeviceBase::DeviceStart();
}

bool LogFile::DeviceStop()
{
	return	LabelDeviceBase::DeviceStop();
}

ReportManageHandleType LogFile::OnDeviceLogInfoReport(LdDataType tDataType, OssJson& jsonReportData)
{
	OssJson& deviceId = jsonReportData["deviceId"];
	OssJson& msg = jsonReportData["msg"];
	OssJson& priority = msg["priority"];
	OssJson& dateTime = msg["dateTime"];
	OssJson& logInfo = msg["logInfo"];

	OssAutoCritical autoCritical(m_fileCritical);
	if (m_hFileHandle == NULL || m_iCurrSize > m_iFileMaxSize)
	{
		if (m_hFileHandle)
		{
			OssCloseFile(m_hFileHandle);
			m_hFileHandle = NULL;
		}
		
		char acFileName[OSS_MAX_PATH];

		m_iFileIndex ++;
		if (m_iFileIndex >= m_iFileNumMax)
		{
			m_iFileIndex = 0;
		}
		OssSnprintf(acFileName,sizeof(acFileName),"%s/log-%d.log", m_acLogPath,m_iFileIndex);//
		m_hFileHandle = OssOpenFile(acFileName,"wb");
		m_iCurrSize = 0;
	}

	if (m_hFileHandle)
	{
		char acTitle[100];
		int iLen = OssSnprintf(acTitle, sizeof(acTitle), "%03d %s %s :", priority.asInt(), dateTime.asCString(), deviceId.asCString());
		OssWriteFile(m_hFileHandle, acTitle, iLen);
		OssWriteFile(m_hFileHandle, logInfo.asCString(), logInfo.Size()-1);//写入文件
		m_iCurrSize += logInfo.Size() + iLen;
	}

	return ReportManage_Continue;
}

/**
	*		初始化日志管理
	*/
void LogFile::InitLogMaster(OssJson& initJson)
{
	OssJson& logPath = initJson["logPath"];
	if (logPath.ValueType() == JSON_STRING_VAL)
	{
		OssStrncpy(m_acLogPath, logPath.asCString(), sizeof(m_acLogPath));
	}
	else
	{
		OssStrncpy(m_acLogPath, "./log", sizeof(m_acLogPath));
	}

	m_iFileNumMax = initJson["fileNumMax"].asInt();
	if (m_iFileNumMax <= 0)
	{
		m_iFileNumMax = 10;
	}

	m_iFileMaxSize = initJson["fileMaxSize"].asInt();
	if (m_iFileMaxSize < 10*1024)
	{
		m_iFileMaxSize = 10*1024;
	}

	if (!OssIsExistDirectory(logPath.asCString()))  //判断目录是否存在
	{
		OssCreateDirectory(logPath.asCString());
	}

	char acFileName[OSS_MAX_PATH];
	OssFindFileData ffd;

	OssSnprintf(acFileName,sizeof(acFileName),"%s/*.log", m_acLogPath);//
	Handle hFind = OssFindFirstFile(acFileName,&ffd);

	if (hFind == NULL)
	{
		OssSnprintf(acFileName,sizeof(acFileName),"%s/log-0.log", m_acLogPath);//
		m_hFileHandle = OssOpenFile(acFileName,"ab+");
		m_iCurrSize = 0;
		m_iFileIndex = 0;

		return ;
	}

	//找当前最大的序号
	int iMaxIndex = 0;
	do 
	{
		if (OssStrcmp(ffd.cFileName,".") == 0 || OssStrcmp(ffd.cFileName,"..") == 0 )
		{
			continue;
		}

		char* pcIndex = OssStrstr(ffd.cFileName,"-");

		//如果不符合要求则需要删除本文件
		if (pcIndex == NULL)
		{
			OssSnprintf(acFileName,sizeof(acFileName),"%s/%s", m_acLogPath,ffd.cFileName);//
			OssDeleteFile(acFileName);
			continue;
		}
		
		//如果大于文件最大个数，则删除
		int iIndex = OssAtoi(pcIndex+1);
		if (iIndex >= m_iFileNumMax)
		{
			OssSnprintf(acFileName, sizeof(acFileName), "%s/%s", m_acLogPath, ffd.cFileName);//
			OssDeleteFile(acFileName);
			continue;
		}

		if (iMaxIndex < iIndex)
		{
			iMaxIndex = iIndex;
		}
	} while (OssFindNextFile(hFind,&ffd));
	OssCloseFindFile(hFind);
	
	//打开最后一个文件
	OssSnprintf(acFileName,sizeof(acFileName),"%s/log-%d.log", m_acLogPath,iMaxIndex);//
	m_hFileHandle = OssOpenFile(acFileName,"ab+");
	if (m_hFileHandle)
	{
		m_iCurrSize = OssGetFileSize(m_hFileHandle);
		m_iFileIndex = iMaxIndex;
	}
}


/**
	 *		获取日志信息请求
	 */
int LogFile::OnGetLogMsg(const OssJson& request, OssJson& response)
{
	copyResponseInfoFromRequest(response, request);
	
	const OssJson& msg = request["msg"];
	int fileIndex = msg["fileIndex"].asInt();

	do
	{
		std::vector<char> fileData;
		char acFileName[OSS_MAX_PATH];
		OssSnprintf(acFileName, sizeof(acFileName), "%s/log-%d.log", m_acLogPath, fileIndex);//
		
		OssAutoCritical autoCritical(m_fileCritical);
		if (fileIndex == m_iFileIndex && m_hFileHandle != nullptr)
		{
			OssFileSeek(m_hFileHandle, 0, SEEK_END);
			int iSize = OssFileTell(m_hFileHandle);
			fileData.resize(iSize);

			OssFileSeek(m_hFileHandle, 0, SEEK_SET);
			OssReadFile(m_hFileHandle, (char*)fileData.data(), iSize);
			OssFileSeek(m_hFileHandle, 0, SEEK_END);
		}
		else
		{
			Handle hFile = OssOpenFile(acFileName, "rb");
			if (hFile == nullptr)
			{
				response["result"] = "open file failed";
				break;
			}

			OssFileSeek(hFile, 0, SEEK_END);
			int iSize = OssFileTell(hFile);
			fileData.resize(iSize);

			OssFileSeek(hFile, 0, SEEK_SET);
			OssReadFile(hFile, (char*)fileData.data(), iSize);
			OssFileSeek(hFile, 0, SEEK_END);
			OssCloseFile(hFile);
		}

		fileData.push_back(0);
		response["msg"]["logInfos"] = fileData.data();

	} while (false);
	
	return MSG_OK;
}





