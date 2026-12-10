#pragma once
#include <algorithmBase/triangle.h>

namespace ld
{
	class StlFile
	{
	public:
		StlFile();
		virtual ~StlFile(void);

		/**
		 *	打开stl文件
		 *@return		返回读取的面片数量
		 */
		static int openStlFile(const char* filePath, std::vector<ld::Triangle3D>& triangles);

		/**
		 *		保存stl文件
		 */
		static int saveStlFile(const char* savePath, const std::vector<ld::Triangle3D>& triangles);

	private:

		/**
		 *		判断是否为二进制文件isBinary
		 */
		static bool IsBinary(Handle hFile, OUT int& expectNumFacets);

		/**
		 *		读取stl文件
		 */
		static int readBinaryStlFile(Handle hFile, std::vector<ld::Triangle3D>& triangles, int expectNumFacets);

		/**
		 *		读取文本stl文件
		 */
		static int readAsciiStlFile(Handle hFile, std::vector<ld::Triangle3D>& triangles);

	private:
	};
}


