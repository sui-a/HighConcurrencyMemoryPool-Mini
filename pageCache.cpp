#include "pageCache.hpp"

void* sui::funcBack(int size)
{
	return (void*)VirtualAlloc(
		NULL,                   // 系统自动选择起始地址
		size,             // 分配大小（字节）
		MEM_COMMIT | MEM_RESERVE, // 同时保留和提交物理内存
		PAGE_READWRITE          // 内存可读写
	);
}

sui::PageCache* sui::PageCache::instance = nullptr;
std::mutex sui::PageCache::mut;
std::mutex sui::PageCache::mutCreate; //互斥锁，保证线程安全
std::function<void* (int)> sui::PageCache::pluginFunction = sui::funcBack;

sui::PageCache::PageCache()
{
	//pagePrev = nullptr;
}

void sui::PageCache::receivePlugin(std::function<void* (int)> backFunc)
{
	pluginFunction = backFunc;
}

void* sui::PageCache::_applyCentralCache(size_t size)
{
	assert(pluginFunction);
	return sui::PageCache::pluginFunction(size);
}

sui::PageCache* sui::PageCache::Create()
{
	if (!instance)
	{
		mutCreate.lock();
		if (!instance)
		{
			//创建实例 直接和系统申请内存
			instance = (PageCache*)sui::PageCache::_applyCentralCache(sizeof(PageCache));
			instance = new (instance) sui::PageCache();
		}
		mutCreate.unlock();
	}
	return instance;
}

void sui::PageCache::push(int mmap, sui::span* dat)
{
	_spanList[mmap].push(dat);
}

void* sui::PageCache::allocPage(size_t size)
{
	mut.lock();
	void* obj = _allocPage(size);
	mut.unlock();
	return obj;
}

void* sui::PageCache::_allocPage(size_t size)
{
	if (size == 0)
		return nullptr;  //选择0字节直接返回空

	int spanNumber = size >> PAGE_SIZE; //向上取整为页大小的整数倍
	//if ()
	//{
	//	spanNumber--;  //如果大小为一字节，直接除会映射到1，即2字节区，此时减减，选取正好的一字节
	//}不需要减一，因为后续开头需要强转成span，占用部分内存，如果-1可能某些临界大小的内存块无法切割

	//先从本地寻找空闲的Span， 然后向后寻找较大的Span进行切分
	for (int i = spanNumber; i <= 127; i++)
	{
		//span未进行内存切分，无法通过空闲span来寻找，直接查找是否有span
		span* freeSpan = _spanList[i].spanExist();
		if (freeSpan)
		{
			//寻找到空闲span
			_spanList[i].spDelete(freeSpan); //弹出

			span* newSpan1Prev = freeSpan->_prev; //保存前一个span的指针
			span* newSpan1Next = freeSpan->_next; //保存前一个span的指针
			if (i == spanNumber)
			{
				return freeSpan;  //span管理的内存交由上层切割
			}
			span* newSpan1 = freeSpan;
			span* newSpan2 = (span*)((char*)freeSpan + ((spanNumber + 1) << PAGE_SIZE));

			//进行初始化
			sui::spanInit(newSpan1);
			sui::spanInit(newSpan2);

			//设置页数
			newSpan1->_number = spanNumber + 1;
			newSpan2->_number = i - spanNumber;

			//设置开头结尾
			newSpan1->_start = (void*)((char*)newSpan1 + sizeof(sui::span)); //设置开头
			newSpan1->_end = (void*)((char*)newSpan1 + ((spanNumber + 1) << PAGE_SIZE));  //设置末尾
			newSpan2->_start = (void*)((char*)newSpan2 + sizeof(sui::span)); //设置开头
			newSpan2->_end = (void*)((char*)newSpan2 + ((i - spanNumber) << PAGE_SIZE));  //设置末尾

			//添加进链表
			_spanList[i - spanNumber - 1].push(newSpan2);

			//设置链接
			newSpan1->_prev = newSpan1Prev;
			newSpan1->_next = newSpan2;
			newSpan2->_prev = newSpan1;
			newSpan2->_next = newSpan1Next;

			newSpan1->_left = newSpan1->_right = newSpan1;
			newSpan1->_used = true;
			return newSpan1;
		}
	}
	//退出循环则没有找到空闲span


	//向系统申请内存 //至少为一页
	//进行内存申请
	void* obj = pluginFunction(128 << PAGE_SIZE);  //直接申请最大管理内存

	//初始化Span头
	span* newSpan = (span*)obj;
	sui::spanInit(newSpan);

	//设置页数
	newSpan->_number = 128;

	//进行管理区域初始化
	newSpan->_start = (void*)((char*)obj + sizeof(sui::span)); //设置开头
	newSpan->_end = (void*)((char*)obj + (128 << PAGE_SIZE));  //设置末尾

	//添加进span列表
	_spanList[127].push(newSpan);

	return _allocPage(size);  //进行递归，让函数从头执行，对span进行切分
}

void* sui::PageCache::applyCentralCache(size_t size)
{
	////保险措施，实际并不用，
	//if(pagePrev)
	//	pagePrev = nullptr;  //清空上一个span，防止内存合并错误

	return sui::PageCache::_applyCentralCache(size);
}

void sui::PageCache::clearPagePrev()
{
	//pagePrev = nullptr;  //清空上一个span
}

void sui::PageCache::reclaimPage(sui::span* dat)
{
	//判断span前后页是否可以合并
	if (dat->_number >= 128)
	{
		int b = 102;
	}
	
	if (dat->_prev != nullptr)
	{
		//判断是否可用
		if (dat->_prev->_used == false && dat->_prev->_number + dat->_number <= 128)
		{
			//上锁再次判断
			mut.lock();
			if (dat->_prev->_used == false && dat->_prev->_number + dat->_number <= 128)
			{
				
				//可以合并
				if (dat - (dat->_number << 13) != dat->_prev)
				{
					//防止错误
					dat->_prev = nullptr;
				}
				else
				{
					sui::span* prevSpan = dat->_prev;
					sui::span* pprev = prevSpan->_next;
					_spanList[dat->_number - 1].spDelete(prevSpan); //删除当前span
					size_t tt = prevSpan->_number + dat->_number; //增加页数
					if (tt > 128)
					{
						int zzz = 10;
					}
					prevSpan->_end = (void*)((char*)prevSpan + ((prevSpan->_number) << PAGE_SIZE));  //设置末尾
					dat = prevSpan; //将当前span指向前一个span
					dat->_next = pprev;
				}
				
			}
			mut.unlock();
		}
	}
	
	//判断后一个span是否可以合并
	if (dat->_next != nullptr)
	{
		//判断是否可用
		if (dat->_next->_used == false && dat->_next->_number + dat->_number <= 128)
		{
			//上锁再次判断
			mut.lock();
			if (dat->_next->_used == false && dat->_next->_number + dat->_number <= 128)
			{
				
				//可以合并
				if (dat + (dat->_number << 13) != dat->_next)
				{
					//发生错误，直接退出
					dat->_next = nullptr;
				}
				else
				{
					sui::span* nextSpan = dat->_next;
					sui::span* nnext = nextSpan->_next;
					_spanList[nextSpan->_number - 1].spDelete(nextSpan); //删除当前span
					int tt = dat->_number + nextSpan->_number; //增加页数
					if (tt > 128)
					{
						int zzz = 10;
					}
					dat->_next = nnext;
					dat->_end = (void*)((char*)nextSpan + ((nextSpan->_number) << PAGE_SIZE));
				}

				
			}
			mut.unlock();
		}
	}

	//统一添加进链表
	mut.lock();
	dat->_used = false;
	dat->_freeMemory = nullptr;
	dat->_right = dat->_left = dat;
	_spanList[dat->_number - 1].push(dat); //添加进链表
	mut.unlock();
}

void* sui::PageCache::chunkyMemoryApply(int pageCount)
{
	return applyCentralCache(pageCount);
}

void sui::PageCache::chunkyMemoryFree(void* pageMemory)
{
	bool back = VirtualFree(
		pageMemory,    // 释放的起始地址
		0,              // 必须为0（配合MEM_RELEASE）
		MEM_RELEASE     // 关键标志：完全释放地址空间
	);
	assert(back);
}