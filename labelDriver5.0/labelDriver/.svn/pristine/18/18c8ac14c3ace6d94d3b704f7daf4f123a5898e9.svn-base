// TelnetDevice.cpp : 定义 DLL 应用程序的导出函数。
//

#include "pngDecoder.h"
#include <ossString.h>
#include <ossDir.h>
#include <ossTime.h>
#include "lodepng.h"

BEGIN_OSS_MESSAGE_MAP(PngDecoder, LabelDeviceBase)
    OSS_REQUEST_COMMAND("decodeImg", OnDecodeImg)
    OSS_REQUEST_COMMAND("getExtName", OnGetExtName)
END_OSS_MESSAGE_MAP()

PngDecoder::PngDecoder(LabelDeviceBase* pParent)
    :LabelDeviceBase(pParent)
{    
}

PngDecoder::~PngDecoder()
{
}

//如下为必须要求实现的方法;
    /**
     *      初始化实例的方法
     */
bool PngDecoder::DeviceInit(OssJson& initJson)
{
    return LabelDeviceBase::DeviceInit(initJson);
}

/**
*      逆初始化方法
*/
bool PngDecoder::DeviceDeinit()
{
    return LabelDeviceBase::DeviceDeinit();
}

/**
 *      开始主线程
*/
bool PngDecoder::DeviceStart()
{
    return LabelDeviceBase::DeviceStart();
}

/**
 *      停止主线程
*/
bool PngDecoder::DeviceStop()
{
    return LabelDeviceBase::DeviceStop();
}

/**
     *      获取支持的扩展名
     */
int PngDecoder::OnGetExtName(const OssJson& request, OssJson& response)
{
    response["msg"]["ext"] = ".png";
    return MSG_OK;
}

/**
    *		解码图片
    */
int PngDecoder::OnDecodeImg(const OssJson& request, OssJson& response)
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

        if (strcmp(src.asCString() + src.Size() - 5, ".png") != 0)
        {
            response["result"] = "src parameter error";
            return MSG_EXECUTE_ERROR;
        }

        unsigned char* out = nullptr;
        unsigned int iWidth = 0;
        unsigned int iHeight = 0;
        std::vector<Byte>   fileData;
        Handle hFile = OssOpenFile(src.asCString(), "rb");
        if (hFile == nullptr)
        {
            response["result"] = "open file error";
            return MSG_EXECUTE_ERROR;
        }

        int iSize = OssGetFileSize(hFile);
        fileData.resize(iSize+1);
        OssReadFile(hFile, (char*)fileData.data(), iSize);
        fileData[iSize] = 0;
        OssCloseFile(hFile);

        unsigned int ret = lodepng_decode32(&out, &iWidth, &iHeight, fileData.data(), iSize);
        if (ret != 0)
        {
            response["result"] = "falied";
            if (out)
            {
                free(out);
            }
            break;
        }

        //
        response["result"] = "success";
        OssJson& respMsg = response["msg"];
        respMsg["width"] = (int)iWidth;
        respMsg["height"] = (int)iHeight;
        respMsg["format"] = "RGBA";
        respMsg["channelNum"] = 4;
        respMsg["data"].setValue(out, iWidth * iHeight *4);

        free(out);
    } while (false);
	
	return MSG_OK;
}



/**
    *      rgb转 rgba
    */
int PngDecoder::RgbToRgba(std::vector<Byte>& rgb, int iWidth, int iHeight, std::vector<Byte>& rgba)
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



