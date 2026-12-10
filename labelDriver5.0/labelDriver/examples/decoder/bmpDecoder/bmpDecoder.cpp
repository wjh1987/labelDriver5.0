// TelnetDevice.cpp : 定义 DLL 应用程序的导出函数。
//

#include "bmpDecoder.h"
#include <ossString.h>
#include <ossDir.h>
#include <ossTime.h>
#include "bmp.h"

BEGIN_OSS_MESSAGE_MAP(BmpDecoder, LabelDeviceBase)
    OSS_REQUEST_COMMAND("decodeImg", OnDecodeImg)
    OSS_REQUEST_COMMAND("getExtName", OnGetExtName)
END_OSS_MESSAGE_MAP()

BmpDecoder::BmpDecoder(LabelDeviceBase* pParent)
    :LabelDeviceBase(pParent)
{    
}

BmpDecoder::~BmpDecoder()
{
}

//如下为必须要求实现的方法;
    /**
     *      初始化实例的方法
     */
bool BmpDecoder::DeviceInit(OssJson& initJson)
{
    return LabelDeviceBase::DeviceInit(initJson);
}

/**
*      逆初始化方法
*/
bool BmpDecoder::DeviceDeinit()
{
    return LabelDeviceBase::DeviceDeinit();
}

/**
 *      开始主线程
*/
bool BmpDecoder::DeviceStart()
{
    return LabelDeviceBase::DeviceStart();
}

/**
 *      停止主线程
*/
bool BmpDecoder::DeviceStop()
{
    return LabelDeviceBase::DeviceStop();
}

/**
     *      获取支持的扩展名
     */
int BmpDecoder::OnGetExtName(const OssJson& request, OssJson& response)
{
    response["msg"]["ext"] = ".bmp";
    return MSG_OK;
}

/**
    *		解码图片
    */
int BmpDecoder::OnDecodeImg(const OssJson& request, OssJson& response)
{
    OssAutoCritical autoCritical(m_bufferCritical);

    copyResponseInfoFromRequest(response, request);

    const OssJson& msg = request["msg"];
	const OssJson& src = msg["src"];

    do 
    {
        if (src.ValueType() != JSON_STRING_VAL)
        {
            response["result"] = "src parameter error";
            break;
        }

        if (strcmp(src.asCString() + src.Size() - 5, ".bmp") != 0)
        {
            response["result"] = "ext parameter error";
            return MSG_EXECUTE_ERROR;
        }

        int iWidth;
        int iHeight;
        int iChannel;

        if (!readBmp(src.asCString(), m_decodeBuffer, iWidth, iHeight, iChannel))
        {
            WriteLog("can't open %s\n", src.asCString());
            response["result"] = "cannot open src file";
            break;
        }
       
        if (iChannel == 1)
        {
            GrayToRgba(m_decodeBuffer, iWidth, iHeight, m_rgbaBuffer);
        }
        else if(iChannel == 3)
        {
            RgbToRgba(m_decodeBuffer, iWidth, iHeight, m_rgbaBuffer);
        }
        else if (iChannel == 4)
        {
            m_rgbaBuffer = m_decodeBuffer;
        }
        else
        {
            response["result"] = "channel parameter error";
            return MSG_EXECUTE_ERROR;
        }

        //
        response["result"] = "success";
        OssJson& respMsg = response["msg"];
        respMsg["width"] = (int)iWidth;
        respMsg["height"] = (int)iHeight;
        respMsg["format"] = "RGBA";
        respMsg["channelNum"] = 4;
        respMsg["data"].setValue(m_rgbaBuffer.data(), iWidth * iHeight *4);

    } while (false);
	
	return MSG_OK;
}



/**
    *      rgb转 rgba
    */
int BmpDecoder::RgbToRgba(std::vector<Byte>& rgb, int iWidth, int iHeight, std::vector<Byte>& rgba)
{
    rgba.resize(iWidth * iHeight * 4);

    Byte* pRgb = rgb.data();
    Byte* pRgba = rgba.data();
    for (int row = 0; row < iHeight; row++)
    {
        for (int col = 0; col < iWidth; col++)
        {
            pRgba[0] = pRgb[0];
            pRgba[1] = pRgb[1];
            pRgba[2] = pRgb[2];
            pRgba[3] = 255;

            pRgb += 3;
            pRgba += 4;
        }
    }

    return pRgba - rgba.data();
}

/**
     *      gray转 rgba
     */
int BmpDecoder::GrayToRgba(std::vector<Byte>& rgb, int iWidth, int iHeight, std::vector<Byte>& rgba)
{
    rgba.resize(iWidth * iHeight * 4);

    Byte* pGray = rgb.data();
    Byte* pRgba = rgba.data();
    for (int row = 0; row < iHeight; row++)
    {
        for (int col = 0; col < iWidth; col++)
        {
            pRgba[0] = pGray[0];
            pRgba[1] = pGray[0];
            pRgba[2] = pGray[0];
            pRgba[3] = 255;

            pGray += 1;
            pRgba += 4;
        }
    }

    return pRgba - rgba.data();
}



