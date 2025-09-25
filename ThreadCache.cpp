#include "ThreadCache.hpp"

sui::ThreadCache::ThreadCache()
	:_errorFlag(false)

{
	// 初始化错误标志和错误信息
	memset(_errorMessage, 0, sizeof(_errorMessage));
}

sui::ThreadCache::~ThreadCache()
{
	//需要将内存返回给全局线程池

}

void* sui::ThreadCache::applySpace(size_t size)
{
	//对大小进行判断，获取哪一层内存
	if (size > _maxSize)
	{
		//较大内存块，直接从PageCache中申请
		//进行内存对其，对其到页的整数倍   (a + b - 1) & (~(b - 1))向上对齐到b的整数倍
		int PageCount = (size + (1 << 13) - 1) & (~((1 << 13) - 1));

		//进行申请
		void* newMemory = sui::PageCache::Create()->chunkyMemoryApply((PageCount>>13));
		if (!newMemory)
		{
			const char a[] = "fail to apply chunky memory";
			setError(a, sizeof(a));
			return nullptr;
		}
		return newMemory;
	}
	if(size <= 0)
	{
		const char a[] = "request error memory";
		setError(a, sizeof(a));
		return nullptr;
	}

	//进行哈希映射
	int _mmap = sui::memoryAlignment::isInRange(size);

	//进行内存分配
	if (_mmap < 0)
	{
		const char a[] = "request memory alignment error";
		setError(a, sizeof(a));
		return nullptr;
	}


	return localApply(_mmap);
}

void sui::ThreadCache::freeSpace(void* ptr, size_t size)
{
	//对内存进行释放
	if(ptr == nullptr || size <= 0)
	{
		//为空 或者大小设置错误 直接返回不给予释放
		const char a[] = "free error memory";
		setError(a, sizeof(a));
		return;
	}

	if(size > _maxSize)
	{
		//直接调用PageCache接口进行释放

		sui::PageCache::Create()->chunkyMemoryFree(ptr);  //一旦返回失败，则报错
		return;
	}

	//进行哈希映射
	int mmap = sui::memoryAlignment::isInRange(size);

	//对值进行初始化
	*((void**)ptr) = nullptr;

	//进行内存回收
	_m_memoryList[mmap].push(ptr); //将内存块放回到对应的链表中
	_m_memoryList[mmap].subUseSize(); //减少被使用数量

	
	//检测数量，大于_maxSize则返还给span,否则自己使用
	//检测内存块数量
	size_t memCount = 0;
	_m_memoryList[mmap].getCount(&memCount);
	while (memCount > _m_memoryList[mmap].maxSize())  //最大数量根据内存大小来决定，最大512，最少2
	{
		void* newPtr = _m_memoryList[mmap].pop();  //删除不增加使用计数
		if (newPtr == nullptr)
		{
			//全部在使用中
			return;
		}
		memCount--;

		//调用centralCache释放接口
		int recyBack = sui::centralCache::Create()->memoryRecycle(newPtr, mmap);
		if (recyBack == -1)
		{
			//内存回收错误
			const char a[] = "recycle error memory, memory nonexistence";
			setError(a, sizeof(a));
		}
	}

}

bool sui::ThreadCache::hasError() const
{
	return _errorFlag;
}

std::ostream& sui::operator << (std::ostream& os, const ThreadCache& threadCache)
{
	if (threadCache.hasError())
	{
		os << "ThreadCache Error: " << threadCache._errorMessage;
	}
	return os;
}

void sui::ThreadCache::setError(const char* message, size_t size)
{
	_errorFlag = true;
	strncpy_s(_errorMessage, _errorBufferSize, message, size);
}

void sui::ThreadCache::clearErrorFlag()
{
	_errorFlag = false;
	memset(_errorMessage, 0, sizeof(_errorMessage));
}


void* sui::ThreadCache::localApply(int mmap)
{
	void* ptr = _m_memoryList[mmap].pop();
	if (ptr == nullptr)
	{
		//向下申请
		int n = applyDown(mmap);
		if (!n)
		{
			const char a[] = "faile to apply memory";
			setError(a, sizeof(a));
			//申请失败
			return nullptr;
		}

		ptr = _m_memoryList[mmap].pop();
		_m_memoryList[mmap].addUseSize();  //申请成功，增加被使用数量
	}
	
	
	return ptr;
}

int sui::ThreadCache::applyDown(int& mmap)
{
	//根据大小从centralcache申请内存
	
	//申请数量
	int num = 0;
	int _maxSize = _m_memoryList[mmap].maxSize(); //当前层的上限
	{
		num = 262144 / (sui::memoryAlignment::pourMmap(mmap));
		if (num < 2)
		{
			num = 2;
		}
		else if (num > 512)
		{
			num = 512; //限制申请数量在2到512之间
		}
	}

	num = (num > _maxSize ? _maxSize : num); //二层限制 根据实际情况进行限制

	if (_m_memoryList[mmap].useSize() > 0 && num == _maxSize && _maxSize < 512)
	{
		//已经使用过，说明不是第一次申请,并且使用到上限了，进行上限扩充
		//采用前期慢增长，后期快速增长，但限制最大增长速度的策略
		_maxSize = _maxSize << 1; //如果当前上限小于num，则将上限翻倍
		_m_memoryList[mmap].setMaxSize(_maxSize); //更新上限
	}

	//申请数量 num
	//正式向下申请num数量个内存块
	void* ptr = nullptr;
	int n = centralCache::Create()->Allocate(mmap, num, &ptr);
	if (n == -1 || n == 0 || ptr == nullptr)
	{
		//申请失败
		const char a[] = "central cache apply error";
		setError(a, sizeof(a));
		return 0;
	}

	void* ptrCopy = ptr; //保存申请的内存块地址

	_m_memoryList[mmap].push(ptr);
	
	//将获得的内存块进行分配，放入对应的链表中

	return 1;
}
