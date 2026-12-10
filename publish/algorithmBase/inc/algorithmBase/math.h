#ifndef LD_MATH_H
#define LD_MATH_H
#include <vector>


namespace ld {
#ifndef M_PI
#define M_PI  3.14159265358979323846
#endif
	const float FLOAT_EPSILON = 0.000000001f;
	const float FLOAT_MIN_ABS = 0.000000001f;
	const double DOUBLE_MIN_ABS = 0.00000000000000001f;
	const double DOUBLE_MAX = 1.7976931348623157e+308;
	const double DOUBLE_MIN = -1.7976931348623157e+308;

	/**
	 *		三个数中最小的值
	 */
	template<class T>
	inline T minValue(T a, T b, T c)
	{
		return a > b ? (b > c ? c : b) : (a > c ? c : a);
	}

	template<class T>
	inline T maxValue(T a, T b, T c)
	{
		return a > b ? (a > c ? a : c) : (b > c ? b : c);
	}

	template<class T>
	inline T middleValue(T a, T b, T c)
	{
		T minV = minValue(a, b, c);
		T maxV = maxValue(a, b, c);

		if (a != minV && a != maxV)
		{
			return a;
		}
		
		if (b != minV && b != maxV)
		{
			return b;
		}

		return c;
	}

	/**
	 *		获取数组中最大的值
	 */
	template<class T>
	inline T getMax(const std::vector<T>& values)
	{
		T val = 0;
		for (size_t i = 0; i < values.size(); i++)
		{
			if (val < values[i])
			{
				val = values[i];
			}
		}

		return val;
	}

	/**
	 *		获取数组中最大值的位置
	 */
	template<class T>
	inline int getMaxIndex(const std::vector<T>& values)
	{
		int iMaxIndex = 0;

		for (int i = 1; i < values.size(); i++)
		{
			if (values[iMaxIndex] < values[i])
			{
				iMaxIndex = i;
			}
		}

		return iMaxIndex;
	}
}
#endif
