// TelnetDevice.cpp : 定义 DLL 应用程序的导出函数。
//

#include "jpgDecoder.h"
#include <ossString.h>
#include <ossDir.h>
#include <ossTime.h>
#include "jpeglib.h"

BEGIN_OSS_MESSAGE_MAP(JpegDecoder, LabelDeviceBase)
    OSS_REQUEST_COMMAND("decodeImg", OnDecodeImg)
    OSS_REQUEST_COMMAND("getExtName", OnGetExtName)
END_OSS_MESSAGE_MAP()

JpegDecoder::JpegDecoder(LabelDeviceBase* pParent)
    :LabelDeviceBase(pParent)
{    
}

JpegDecoder::~JpegDecoder()
{
}

//如下为必须要求实现的方法;
    /**
     *      初始化实例的方法
     */
bool JpegDecoder::DeviceInit(OssJson& initJson)
{
    return LabelDeviceBase::DeviceInit(initJson);
}

/**
*      逆初始化方法
*/
bool JpegDecoder::DeviceDeinit()
{
    return LabelDeviceBase::DeviceDeinit();
}

/**
 *      开始主线程
*/
bool JpegDecoder::DeviceStart()
{
    return LabelDeviceBase::DeviceStart();
}

/**
 *      停止主线程
*/
bool JpegDecoder::DeviceStop()
{
    return LabelDeviceBase::DeviceStop();
}

/**
     *      获取支持的扩展名
     */
int JpegDecoder::OnGetExtName(const OssJson& request, OssJson& response)
{
    response["msg"]["ext"] = ".jpg";
    return MSG_OK;
}

/**
    *		解码图片
    */
int JpegDecoder::OnDecodeImg(const OssJson& request, OssJson& response)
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

        if (strcmp(src.asCString() + src.Size()-5, ".jpg") != 0)
        {
            response["result"] = "src parameter error";
            return MSG_EXECUTE_ERROR;
        }

        struct jpeg_decompress_struct cinfo;
        struct jpeg_error_mgr jerr;

        memset(&cinfo, 0, sizeof(cinfo));
        memset(&jerr,0,sizeof(jerr));

        Handle infile;

        if ((infile = OssOpenFile(src.asCString(), "rb")) == NULL) 
        {
            WriteLog("can't open %s\n", src.asCString());
            response["result"] = "cannot open src file";
            break;
        }


        cinfo.err = jpeg_std_error(&jerr);

        jpeg_create_decompress(&cinfo);

        jpeg_stdio_src(&cinfo, (FILE*)infile);

		//jpeg_read_header第二个参数需要传入false，否则如果jpg是无图片数据的，内部会调用exit函数，导致整个程序退出。
        if (jpeg_read_header(&cinfo, FALSE) != JPEG_HEADER_OK)
        {
            WriteLog("read jpg header info failed %s\n", src.asCString());
            response["result"] = "read jpg header info failed";
            break;
        }

        jpeg_start_decompress(&cinfo);

        int row_stride = cinfo.output_width * cinfo.output_components;
        /* Make a one-row-high sample array that will go away when done with image */

        int bufMax = row_stride * cinfo.image_height;
        if (m_decodeBuffer.size() < bufMax)
        {
            m_decodeBuffer.resize(bufMax);
        }


        long counter = 0;
        JSAMPROW row_pointer[1];
        while (cinfo.output_scanline < cinfo.output_height) {
            row_pointer[0] = &m_decodeBuffer[cinfo.output_scanline * row_stride];
            jpeg_read_scanlines(&cinfo, row_pointer, 1);
        }

        jpeg_finish_decompress(&cinfo);
        jpeg_destroy_decompress(&cinfo);
        
        OssCloseFile(infile);

        if (cinfo.output_components == 1)
        {
            GrayToRgba(m_decodeBuffer, cinfo.image_width, cinfo.image_height, m_rgbaBuffer);
        }
        else if(cinfo.output_components == 3)
        {
            RgbToRgba(m_decodeBuffer, cinfo.image_width, cinfo.image_height, m_rgbaBuffer);
        }
        else 
        {
            WriteLog("output_components(%d) error,file:%s\n", cinfo.output_components, src.asCString());
            response["result"] = "output_components error";
            break;
        }

        //
        response["result"] = "success";
        OssJson& respMsg = response["msg"];
        respMsg["width"] = (int)cinfo.image_width;
        respMsg["height"] = (int)cinfo.image_height;
        respMsg["format"] = "RGBA";
        respMsg["channelNum"] = 4;
        respMsg["data"].setValue(m_rgbaBuffer.data(), cinfo.image_width* cinfo.image_height*4);

    } while (false);
	
	return MSG_OK;
}



/**
    *      rgb转 rgba
    */
int JpegDecoder::RgbToRgba(std::vector<Byte>& rgb, int iWidth, int iHeight, std::vector<Byte>& rgba)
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
int JpegDecoder::GrayToRgba(std::vector<Byte>& rgb, int iWidth, int iHeight, std::vector<Byte>& rgba)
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


