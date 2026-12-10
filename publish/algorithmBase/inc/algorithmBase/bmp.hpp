#ifndef __LD_BMP_H__
#define __LD_BMP_H__

#include <vector>
#include "ossLib.h"

namespace ld {

bool saveBmp(const std::vector<Byte>& data, int width, int height, int channel, const char* filename);

bool readBmp(const char* bmpFilePath, std::vector<Byte>& bgrData, int& width, int& height
    , int& channel);

bool convertBgrToGray(std::vector<char>& bgrData, int width, int height
    , std::vector<char>& grayData);

};
#endif