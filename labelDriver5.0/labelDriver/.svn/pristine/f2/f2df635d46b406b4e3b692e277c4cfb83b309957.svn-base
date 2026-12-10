#ifndef __BMP_UTIL__
#define __BMP_UTIL__

#include <stdio.h>
#include <string.h>
#include <vector>
#include "ossLib.h"
#include "ossDir.h"

#pragma  pack(1)
typedef struct tagBITMAPFILEHEADER {
	short bfType;
	int bfSize;
	short bfReserved1;
	short bfReserved2;
	int bfOffBits;
} BITMAPFILEHEADER, *LPBITMAPFILEHEADER, *PBITMAPFILEHEADER;
typedef struct tagBITMAPINFOHEADER {
	int biSize;
	int biWidth;
	int biHeight;
	short biPlanes;
	short biBitCount;
	int biCompression;
	int biSizeImage;
	int biXPelsPerMeter;
	int biYPelsPerMeter;
	int biClrUsed;
	int biClrImportant;
} BITMAPINFOHEADER, *LPBITMAPINFOHEADER, *PBITMAPINFOHEADER;

typedef struct tagRGBQUAD {
	char rgbBlue;
	char rgbGreen;
	char rgbRed;
	char rgbReserved;
} RGBQUAD;
#pragma  pack()

static bool saveBmp(const char *data, int width, int height, int channel, const char *filename)
{
	BITMAPINFOHEADER pHeader; //定义信息头        
	pHeader.biSize = sizeof(BITMAPINFOHEADER);
	pHeader.biWidth = width;
	pHeader.biHeight = -height;
	pHeader.biPlanes = 1;
	pHeader.biBitCount = 8 * channel;
	pHeader.biCompression = 0;
	pHeader.biSizeImage = width * height * channel;
	pHeader.biXPelsPerMeter = 0;
	pHeader.biYPelsPerMeter = 0;
	pHeader.biClrUsed = 0;
	pHeader.biClrImportant = 0;
	
	FILE* fp = fopen(filename, "wb");
	if (fp)
	{
		BITMAPFILEHEADER fheader = { 0 };
		fheader.bfType = 'M' << 8 | 'B';
		int offset = sizeof(BITMAPINFOHEADER) + sizeof(BITMAPFILEHEADER);
		std::vector<RGBQUAD> quads;
		if (channel == 1)
		{
			quads.resize(256);
			for (int i = 0; i < 256; i++)                        //遍历源图像的颜色表并转换，然后写入目标文件
			{
				quads[i].rgbBlue = quads[i].rgbGreen = quads[i].rgbRed = i;
				quads[i].rgbReserved = 0;
			}
			offset += sizeof(RGBQUAD) * 256;
		}
		fheader.bfSize = offset + pHeader.biSizeImage;
		fheader.bfOffBits = offset;
		fwrite(&fheader, 1, sizeof(fheader), fp);
		fwrite(&pHeader, 1, sizeof(BITMAPINFOHEADER), fp);
		if (channel == 1)
		{
			fwrite(quads.data(), 1, sizeof(RGBQUAD) * 256, fp);
			fwrite(data, 1, pHeader.biSizeImage, fp);
		}
		else
		{
			//swap rgb to bgr
			std::vector<char> bgrData;
			bgrData.resize(pHeader.biSizeImage);
			char *dst_b= bgrData.data();
			char *dst_g = dst_b + 1;
			char *dst_r = dst_b + 2;
			const char *src_r = data;
			const char *src_g = data + 1;
			const char *src_b = data + 2;
			for (int i = 0; i < pHeader.biSizeImage; i += 3)
			{
				dst_r[i] = src_r[i];
				dst_g[i] = src_g[i];
				dst_b[i] = src_b[i];
			}
			fwrite(bgrData.data(), 1, pHeader.biSizeImage, fp);
		}
		fclose(fp);
		return true;
	}
	return false;
}

static bool readBmp(const char *bmpName, std::vector<Byte> &bgrData, int &width, int &height,int& channel)
{
    Handle fp = OssOpenFile(bmpName,"rb");
    if (fp == NULL)  //以二进制的方式打开文件
    {
        return false;
    }

	BITMAPFILEHEADER fileHeader;
    if (OssReadFile(fp,(char*) & fileHeader, sizeof(BITMAPFILEHEADER)) != sizeof(BITMAPFILEHEADER))  //跳过BITMAPFILEHEADE
    {
		OssCloseFile(fp);
        return false;
    }
    BITMAPINFOHEADER header;
	OssReadFile(fp,(char*) & header, sizeof(BITMAPINFOHEADER));   //从fp中读取BITMAPINFOHEADER信息到header中,同时fp的指针移动
	width = header.biWidth;
	height = abs(header.biHeight);
	channel = header.biBitCount / 8;
	
	if ((width % 4) != 0 )
	{
		int iTmp = width + 4 - (width % 4);
		if (header.biSizeImage >= iTmp* height* channel)
		{
			width = iTmp;//宽度必须4字节对齐，如果不为4的倍数，保存图片时会自动补齐
		}
	}
   
    int linebyte = width * channel;
    if (channel == 4 || channel == 3 || channel == 1)
    {
        bgrData.resize(channel * width * height);
		OssFileSeek(fp, fileHeader.bfOffBits, SEEK_SET);
		if (header.biHeight > 0)
		{
			for (int i = height - 1; i >= 0; i--)
			{
				OssReadFile(fp,(char*)bgrData.data() + linebyte * i, linebyte);
			}
		}
		else
		{
			for (int i = 0;i < height; i++)
			{
				OssReadFile(fp, (char*)bgrData.data() + linebyte * i, linebyte);
			}
		}
    }
	OssCloseFile(fp);

	if (bgrData.size() != channel * width * height)
	{
		return false;
	}

    return true;
}

static bool convertBgrToGray(std::vector<char> &bgrData, int width, int height, std::vector<char> &grayData)
{
    if (bgrData.size() == width * height * 3)
    {
        int size = width * height;
        grayData.resize(size);
        for (size_t i = 0; i < size; i++)
        {
            grayData[i] = (bgrData[3 * i] + bgrData[3 * i + 1] + bgrData[3 * i + 2]) / 3;
        }
        return true;
    }
    return false;
}

#endif