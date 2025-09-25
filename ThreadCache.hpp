#pragma once
#include "centralCache.hpp"
#include "Common.hpp"
#include "pageCache.hpp"


//class sui::ThreadCache;


namespace sui
{
	class ThreadCache;

	extern __declspec(thread) sui::ThreadCache threadCache;
	extern __declspec(thread) sui::ThreadCache* pthreadCache;


	std::ostream& operator << (std::ostream& os, const ThreadCache& threadcache);

	//内存池类
	class ThreadCache
	{
	public:
		//构造函数
		ThreadCache();

		//单例模式实现
		static ThreadCache* Create()
		{
			std::cout << "调用成功" << std::endl;
			if (1)
			{
				
			}
			return nullptr;
		}

		//析构函数
		~ThreadCache();

		//申请和释放空间接口
		void* applySpace(size_t size);
		void freeSpace(void* ptr, size_t size);

		//是否有错误发生
		bool hasError() const;

		//设置输出
		friend std::ostream& operator << (std::ostream& os, const ThreadCache& threadcache);

		//清空错误标志位
		void clearErrorFlag();

		//向下申请内存接口
		int applyDown(int& size);

	private:
		//内存映射列表
		/*
			[0 -> 128] 8字节对齐 16层
			(128 -> 1024] 16 56层
			(1024 -> 8*1024] 128 56层
			(8*1024 -> 64*1024] 1kb 56层
			(64*1024 -> 256*1024] 8kb对齐 24层
			一共[0, 208)
			*/
		MemoryList _m_memoryList[209];  //增加一层其他型号内存池
		//设置最大分配内存  256kb
		static const size_t _maxSize = 256 * 1024; //选择类内而非全局设置静态常量 防止命名污染  

		//错误标志位
		bool _errorFlag;
		//错误信息
		char _errorMessage[256];
		//错误缓冲区大小
		size_t _errorBufferSize = 256;

		//设置错误信息接口
		void setError(const char* message, size_t size);

		//进行本地内存分配
		void* localApply(int mmap);
	};

	//使用输出流重载<<操作符输出错误信息
	std::ostream& operator << (std::ostream& os, const ThreadCache& threadcache);

	//int ab = 0;
}
inline __declspec(thread) sui::ThreadCache threadCache;
//inline __declspec(thread) sui::ThreadCache* pthreadCache = nullptr;