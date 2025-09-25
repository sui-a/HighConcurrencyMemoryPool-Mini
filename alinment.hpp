#pragma once
#include <iostream>

#define PageShifet 13 //一页大小8k

namespace sui
{

	//内存对齐类
	class memoryAlignment
	{
	public:
		//判断内存范围
		/*
			size小于等于零返回-1
			其余根据大小返回对应组
		*/
		static int isInRange(const size_t size);

		static int pourMmap(const int mmap);


	private:
		static inline int _isInRange(const size_t size, const size_t alignment);
	};

	//页对齐类
	class pageAlignment
	{
	public:
		//对应page申请页数
		static size_t getPageNum(const int size);
	};
}