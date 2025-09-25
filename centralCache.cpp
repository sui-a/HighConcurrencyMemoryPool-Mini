#include "centralCache.hpp"

sui::centralCache* sui::centralCache::instance; //单例模式
std::mutex sui::centralCache::mut; //互斥锁

sui::centralCache::centralCache()
{
	centralCacheMmapUsed = nullptr;
	centralCacheMmapFree = nullptr;
	_mmapCount = 512;
}

sui::centralCache::~centralCache()
{

}

sui::centralCache* sui::centralCache::Create()
{
	if(!instance)
	{
		//为空则上锁，再次检查是否为空
		mut.lock();
		if (!instance)
		{
			//创建实例
			//根据下一层索取内存来创建
			//instance = (centralCache*)malloc(sizeof(centralCache));
			
			//向下一层申请
			instance = (centralCache*)(sui::PageCache::Create()->applyCentralCache(sizeof(centralCache)));
			instance = new (instance) centralCache();
		}
		mut.unlock();
	}
	return instance;
}

int sui::centralCache::Allocate(int mmap, int count, void** target)
{
	if (target == nullptr)
	{
		return -1; //错误，目标指针不能为空
	}
	
	//查找本地span，查看是否有足够的缓存
	//从spanlist中查找
	void* ptr = nullptr;
	_spanLists[mmap].lock();
	span* freeSpan = _spanLists[mmap].findFreeSpan();
	
	if(freeSpan != nullptr)
	{
		
		//找到空闲span //进行分配

		*target = freeSpan->_freeMemory;
		freeSpan->_freeMemory = *((void**)freeSpan->_freeMemory);
		int memN = 1;  //至少有一块内存
		void* back = *target;
		spanToMemoryMmap(freeSpan, back);

		while (memN < count)
		{
			//获取到下一个内存块
			if(freeSpan->_freeMemory)
				freeSpan->_freeMemory = *((void**)freeSpan->_freeMemory);

			back = *(void**)back;
			if (back == nullptr)
				break;

			spanToMemoryMmap(freeSpan, back);
			memN++;
		}
		freeSpan->_useCount += memN; //更新使用数量
		if(back)
		{
			*(void**)back = nullptr;
		}
		_spanLists[mmap].unlock();

		return memN; //返回申请的数量
	}

	_spanLists[mmap].unlock();
	//不存在空闲span，则向下一层索取span
	size_t size = sui::memoryAlignment::pourMmap(mmap);
	//申请内存
	span* newSpan = (span*)sui::PageCache::Create()->allocPage(size * count);
	if(newSpan == nullptr)
	{
		return -1; //申请失败
	}

	int splitN = sui::spanSplit(newSpan, size);

	//进行获取
	*target = newSpan->_freeMemory;
	newSpan->_freeMemory = *((void**)newSpan->_freeMemory);
	int memN = 1;
	void* back = *target;
	spanToMemoryMmap(newSpan, back);
	
	//循环获取
	while ( memN < count)
	{
		//获取到下一个内存块
		if(newSpan->_freeMemory)
			newSpan->_freeMemory = *((void**)newSpan->_freeMemory);

		back = *(void**)back;
		if (back == nullptr)
			break;

		spanToMemoryMmap(newSpan, back);
		memN++;
	}
	if(back)
	{
		*(void**)back = nullptr;
	}
	newSpan->_useCount += memN; //更新使用数量

	//添加进链表
	_spanLists[mmap].lock();
	_spanLists[mmap].push(newSpan);
	_spanLists[mmap].unlock();

	return memN;
}


void sui::centralCacheMmapInit(centralCacheMmap* dat)
{
	dat->next = nullptr;
	dat->_memory = nullptr;
	dat->_span = nullptr;
}

void sui::centralCache::spanToMemoryMmap(span* dat, void* mem)
{
	_spanLists[208].lock();
	_spanToMemoryMmap(dat, mem);
	_spanLists[208].unlock();
}


void sui::centralCache::_spanToMemoryMmap(span* dat, void* mem)
{
	if (centralCacheMmapFree == nullptr)
	{
		//空闲映射窗口为0
		//进行申请
		span* newMmapMem = (span*)sui::PageCache::Create()->allocPage(sizeof(centralCacheMmap) * _mmapCount);

		sui::PageCache::Create()->clearPagePrev(); //断开链接，防止误合并
		if(newMmapMem->_prev)
		{
			newMmapMem->_prev->_next = nullptr; //断开前一个的链接
			newMmapMem->_prev = nullptr;
		}
		if(newMmapMem->_next)
		{
			newMmapMem->_next->_prev = nullptr; //断开后一个的链接
			newMmapMem->_next = nullptr;
		}

		//进行切分
		int splitN = sui::spanSplit(newMmapMem, sizeof(centralCacheMmap));
		newMmapMem->_useCount += 1; //设置大于零，防止意外被合并

		while (newMmapMem->_freeMemory)
		{
			void* newMemory = newMmapMem->_freeMemory;
			newMmapMem->_freeMemory = *((void**)newMmapMem->_freeMemory);
			centralCacheMmap* newMmap = (centralCacheMmap*)newMemory;
			centralCacheMmapInit(newMmap);
			newMmap->next = centralCacheMmapFree;
			centralCacheMmapFree = newMmap;
		}
		//进行存储span
		_spanLists[208]._push(newMmapMem);
		_spanToMemoryMmap(dat, mem);
		return;
	}

	//进行链表删除和插入
	centralCacheMmap* newUsed = centralCacheMmapFree;
	centralCacheMmapFree = centralCacheMmapFree->next;
	newUsed->next = centralCacheMmapUsed;
	centralCacheMmapUsed = newUsed;

	//配置映射
	newUsed->_memory = mem;
	newUsed->_span = dat;
}

int sui::centralCache::memoryRecycle(void* memory, int listMmap)
{
	_spanLists[208].lock();
	if (centralCacheMmapUsed == nullptr)
	{
		_spanLists[208].unlock();
		return -1;
	}

	centralCacheMmap* front = nullptr;
	centralCacheMmap* back = centralCacheMmapUsed;

	//后续使用双指针进行遍历
	while (back)
	{
		if (back->_memory == memory)
		{
			if (front != nullptr)
			{
				front->next = back->next;
			}
			else if(front == nullptr)
				centralCacheMmapUsed = centralCacheMmapUsed->next;

			span* spanMmap = back->_span;

			//进行初始化，防止失误越界
			back->_memory = back->_span = nullptr;
			back->next = centralCacheMmapFree;
			centralCacheMmapFree = back;

			_spanLists[208].unlock();//找到之后不需要上锁

			_spanLists[listMmap].lock();
			_spanLists[listMmap].spDelete(spanMmap); //从链表中删除
			_spanLists[listMmap].unlock();
			
			//移除后不需要上锁
			spanMmap->_useCount--;
			if (spanMmap->_useCount == 0)
			{
				//当span完整时，还给pageCache。
				sui::PageCache::Create()->reclaimPage(spanMmap);
			}
			return 1;
		}
		front = back;
		back = back->next;
	}
	_spanLists[208].unlock();
	//没有映射关系，则错误
	return -1;
}
