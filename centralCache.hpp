#pragma once
#include "Common.hpp"
#include <new>
#include "pageCache.hpp"

namespace sui
{
	class centralCache;

	struct centralCacheMmap
	{
		void* _memory = nullptr;
		span* _span = nullptr;
		centralCacheMmap* next = nullptr;
	};

	//初始化
	void centralCacheMmapInit(centralCacheMmap* dat);

	//全局内存池
	class centralCache
	{
	public:
		centralCache();

		~centralCache();

		//创建单例对象
		static centralCache* Create();

		//分配内存接口 // 传入mmap, 期望申请块数量，输出型参数 返回获得的内存块的数量
		int Allocate(int mmap, int count, void** target);

		//span内存映射接口
		void spanToMemoryMmap(span* dat, void* mem);
		
		//内存回收接口
		int memoryRecycle(void* memory, int listMmap);
		

	private:
		//208个 span链表
		spanList _spanLists[209];  //内部自带锁 多线程访问单条链表才加锁 第209用来存储centralCache自用链表
		static std::mutex mut;
		static centralCache* instance; //单例模式

		//内存映射表
		centralCacheMmap* centralCacheMmapUsed;  //正在使用
		centralCacheMmap* centralCacheMmapFree;  //非使用状态
		int _mmapCount;  //下一次申请映射窗口的数量

		void _spanToMemoryMmap(span* dat, void* mem);
	};
}
