//#ifndef CAMPARAM_H
//#define CAMPARAM_H
//
//#include <opencv2/core.hpp>
//
//namespace ld
//{
//	class MonocularParam
//	{
//	public:
//		MonocularParam();
//		virtual ~MonocularParam();
//
//		MonocularParam& operator=(const MonocularParam& other);
//
//		bool save(cv::FileStorage fs);
//		bool save(const char* saveFile);
//
//		/**
//		 *		加载内参
//		 */
//		bool loadFromFile(const char* pcFilePath);
//		bool loadFromMemory(const char* pcData, int iLen);
//		bool load(cv::FileStorage fs);
//
//		bool clear();
//
//		cv::Size size;
//		//摄像机内参数矩阵 M=[fx γ u0,0 fy v0,0 0 1]
//		cv::Mat cameraMatrix = cv::Mat(3, 3, CV_64F, cv::Scalar::all(0));;
//		//摄像机的5个畸变系数k1,k2,p1,p2,k3
//		cv::Mat distCoeff = cv::Mat(1, 5, CV_64F, cv::Scalar::all(0));
//		cv::Mat p;
//		cv::Mat R;
//
//	};
//
//	class StereoCamParam
//	{
//	public:
//		StereoCamParam();
//		StereoCamParam(const StereoCamParam& camParam);
//		
//		~StereoCamParam();
//
//		/**
//		 *		通过yaml内容数据加载
//		 *@yamlData		知像yaml内容的字符串
//		 */
//		bool load(const char* yamlData);
//
//		/**
//		 *		通过yaml文件路径加载
//		 *@yamlFilePath		指向yaml文件的路径。
//		 */
//		bool loadByFile(const char* yamlFilePath);
//
//		/**
//		 *		保存到指定文件中
//		 */
//		bool saveToFile(const char* yamlFilePath);
//
//		/**
//		 *		计算矫正参数
//		 */
//		void stereoRectify();
//
//		/**
//		 *		缩放参数
//		 */
//		bool zoom(double dScale);
//
//		/**
//		 *		设置Q矩阵
//		 */
//		bool setQMat(const cv::Mat &q);
//
//		void clear();
//
//		StereoCamParam& operator=(const StereoCamParam& camParam);
//
//		cv::Size size;
//
//		MonocularParam	camL;
//		MonocularParam	camR;
//
//		cv::Mat steroRotation;
//		cv::Mat steroTranslation;
//		cv::Mat Q;
//		
//		std::string deviceID;
//		std::string lastTime; // 新增最后标定修改时间YYYYMMDDhhmmss
//	};
//}
//#endif // REMAP_POINTS_H
