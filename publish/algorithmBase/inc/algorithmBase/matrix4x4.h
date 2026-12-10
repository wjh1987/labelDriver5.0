#ifndef MATRIX4x4_H
#define MATRIX4x4_H
#include <vector>


namespace ld {
	//rt矩阵的大小
	#define RT_MAT_SIZE		16
	class Point3D;

	class Matrix4x4
	{
	public:
		Matrix4x4();
		Matrix4x4(const Matrix4x4& other);
		Matrix4x4(const double data[RT_MAT_SIZE]);
		
		/**
		 *		设置位姿
		 */
		void setPose(const double data[RT_MAT_SIZE]);

		/**
		 *		通过旋转角设置RT矩阵，依次绕Z、Y、X轴旋转
		 *@zYaw			绕Z轴旋转的角度(弧度)
		 *@yPitch		绕Y轴旋转的角度(弧度)
		 *@xRoll		绕X轴旋转的角度(弧度)
		 */
		void setPoseByYpr(double zYaw , double yPitch, double xRoll);

		/**
		 *		设置平移量Translation
		 */
		void setTranslation(const ld::Point3D& translation);

		/**
		 *		添加移动向量(在原来Pose的基础上增加移动)
		 *		[translation转为RT]*[原来的Pose]*[坐标]
		 */
		void addTranslation(const ld::Point3D& translation);

		/**
		 *		添加旋转位姿(在原来pose的基础上增加旋转)
		 *		[rotate]*[原来的Pose]*[坐标]
		 */
		void addPose(const Matrix4x4& pose);

		/**
		 *		添加旋转位姿(在原来pose的基础上增加旋转)
		 *		[rotate]*[原来的Pose]*[坐标]
		 */
		void addRotate(const Matrix4x4& rotate);

		/**
		 *		通过两个向量计算旋转矩阵,将向量srcVector旋转到dstVector重合的位置的旋转矩阵
		 *		增加后的pose = (R)*(原理的pose)
		 *@srcVector		待旋转的向量
		 *@dstVector		目标向量
		 *@return			当两个向量平行时返回false(平行无法确定旋转轴)		
		 */
		bool addRotateRtByVector(const ld::Point3D& srcVector, const ld::Point3D& dstVector);

		/**
		 *		通过旋转向量和角度计算旋转矩阵
		 *@rotateVector		旋转向量
		 *@radian			逆时针方向的旋转弧度
		 */
		bool addRotateRtByVector(const ld::Point3D& rotateVector, double theta);

		/**
		 *		通过旋转角增加RT矩阵，依次绕Z、Y、X轴旋转
		 *@zYaw			绕Z轴旋转的角度(弧度)
		 *@yPitch		绕Y轴旋转的角度(弧度)
		 *@xRoll		绕X轴旋转的角度(弧度)
		 */
		bool addPoseByYpr(double zYaw, double yPitch, double xRoll);

		/**
		 *		设置先平移后旋转的RT矩阵
		 */
		void setTranslateRotateRt(const ld::Point3D& translation, double zYaw, double yPitch, double xRoll);

		/**
		 *		通过两个向量计算旋转矩阵,将向量srcVector旋转到dstVector重合的位置的旋转矩阵
		 *@srcVector		待旋转的向量
		 *@dstVector		目标向量
		 *@return			当两个向量平行且方向相反时返回false(平行无法确定旋转轴)，不同的旋转轴，旋转的效果不一样
		 */
		bool setRotateRtByVector(const ld::Point3D& srcVector, const ld::Point3D& dstVector);

		/**
		 *		通过旋转向量和角度计算旋转矩阵
		 *@rotateVector		旋转向量
		 *@radian			逆时针方向的旋转弧度
		 */
		void setRotateRtByVector(const ld::Point3D& rotateVector, double theta);

		

		/**
		 *		初始化位姿为单位阵
		 */
		void initIdentityTransform(void);

		Matrix4x4& operator=(const Matrix4x4& other);
		Matrix4x4 operator*(const Matrix4x4& other) const;
		void operator*=(const Matrix4x4& other);

		/**
		 *		获取数据地址()
		 */
		double* data();
		const double* data() const;

		/**
		 *		求逆
		 */
		bool inverse();

		ld::Matrix4x4 getInverse()const;
	private:
		union
		{
			double m_data[RT_MAT_SIZE];
			double m_dataMatrix[4][4];
		};
	};
}

// 重载 << 运算符
//template<class T>
//std::ostream& operator<<(std::ostream& os, const ld::Matrix4x4<T>& matrix);

//ld::Point3D operator-(const ld::Point3D& a, const ld::Point3D& b);

#endif
