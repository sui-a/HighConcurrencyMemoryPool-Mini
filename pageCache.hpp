#pragma once 
#include "Common.hpp"
#include <functional>
#include <Windows.h>

#define PAGE_SIZE 13 //定义页大小为4KB

namespace sui
{
	void* funcBack(int size);

	class PageCache
	{
	public:
		PageCache();

		//向系统申请内存
		void* allocPage(size_t size);
		void* _allocPage(size_t size);

		//单例模式
		static PageCache* Create();

		//向centralCache提供实例化接口 由centralCache实例化时调用
		static void* _applyCentralCache(size_t size);
		void* applyCentralCache(size_t size);
		//接收插件，兼容不同系统
		static void receivePlugin(std::function<void* (int)> backFunc);

		//添加进列表
		void push(int mmap, sui::span* dat);

		//清空页指针缓存
		void clearPagePrev();

		//页回收接口
		void reclaimPage(sui::span* dat);

		//直接管理大块内存接口
		void* chunkyMemoryApply(int pageCount);
		void chunkyMemoryFree(void* pageMemory);


	private:
		//span链表
		spanList _spanList[128];  //以页的形式存储，每个spanList对应下表+1个页大小的span
		static PageCache* instance; //单例模式的实例
		static std::mutex mut; //互斥锁，保证线程安全
		static std::mutex mutCreate; 
		//插件函数指针，接收不同系统的插件
		static std::function<void* (int)> pluginFunction;
		////设置页缓存
		//span* pagePrev;
	};
}