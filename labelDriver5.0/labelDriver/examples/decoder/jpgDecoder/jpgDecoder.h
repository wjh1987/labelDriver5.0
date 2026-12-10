#ifndef JPG_DECODER_H
#define JPG_DECODER_H
#include <hash/ossHashTable.h>
#include "labelDeviceBase.hpp"

class JpegDecoder : public LabelDeviceBase
{
public:
    JpegDecoder(LabelDeviceBase* pParent);
    virtual ~JpegDecoder();

    //如下为必须要求实现的方法;
     /**
      *      初始化实例的方法
      */
    virtual bool DeviceInit(OssJson& initJson) override;

    /**
   *      逆初始化方法
   */
    virtual bool DeviceDeinit() override;

    /**
     *      开始主线程
    */
    virtual bool DeviceStart() override;

    /**
     *      停止主线程
    */
    virtual bool DeviceStop() override;

    //声明消息映射表
    DECLARE_OSS_MESSAGE_MAP()

    /**
    *		解码图片
    */
    int OnDecodeImg(const OssJson& request, OssJson& response);

    /**
     *      获取支持的扩展名
     */
    int OnGetExtName(const OssJson& request, OssJson& response);
private:
   
    /**
     *      rgb转 rgba
     */
    int RgbToRgba(std::vector<Byte>& rgb,int iwidth,int iHeight,std::vector<Byte>& rgba);

    /**
     *      gray转 rgba
     */
    int GrayToRgba(std::vector<Byte>& rgb, int iwidth, int iHeight, std::vector<Byte>& rgba);
private:
    std::vector<Byte>   m_decodeBuffer;
    std::vector<Byte>   m_rgbaBuffer;
    OssCritical        m_bufferCritical;
};

#endif