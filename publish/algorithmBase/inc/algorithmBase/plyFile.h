#ifndef PLY_FILE_H
#define PLY_FILE_H

#include <vector>
#include "point3d.h"
#include "lineSegment.h"
#include "triangle.h"

namespace ld {
	class PlyFile
	{
	public:
		PlyFile();
		~PlyFile();

		/**
		 *		保存到ply文件
		 */
		static int saveToPlyFile(const std::vector<ld::Point3D>& points, const char* saveFilePath);
		static int saveToPlyFile(const std::vector<ld::Point3D>& points, const std::vector<ld::Point3D>& normals
				, const char* saveFilePath);

		static int saveToPlyFile(const std::vector<ld::LineSegment>& segments, const char* saveFilePath);
		static int saveToPlyFile(const std::vector<ld::Triangle3D>& triangles, const char* saveFilePath);

		/**
		 *		读取ply文件
		 */
		static int readPlyFile(const char* filePath
			, OUT std::vector<ld::Point3D>& points, OUT std::vector<ld::Point3D>& normals, OUT std::vector<double>& confidences);
		static int readPlyFile(const char* filePath
			, OUT std::vector<ld::Point3D>& points, OUT std::vector<ld::Point3D>& normals);
		static int readPlyFile(const char* filePath, OUT std::vector<ld::Point3D>& points);
		static int readPlyFile(const char* filePath, OUT std::vector<ld::LineSegment>& segments);
		static int readPlyFile(const char* filePath, OUT std::vector<ld::Point3D>& points,OUT std::vector<ld::LineSegment>& segments);
		static int readPlyFile(const char* filePath, OUT std::vector<ld::Triangle3D>& triangles);
	};
}


#endif
