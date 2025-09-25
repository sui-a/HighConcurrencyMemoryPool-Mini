#include "memoryList.hpp"


sui::MemoryList::MemoryList()
	:_MemoryListHead(nullptr),
	_maxSize(1)
{
	//
}

void sui::MemoryList::push(void* ptr)
{
	//用于增加容量
	void* back = ptr;
	while (*(void**)back)  //找到ptr最后一个节点
	{
		back = *(void**)back;
	}
	*(void**)back = _MemoryListHead;  //最后一个节点链接上原本的链表头部
	_MemoryListHead = ptr;
}

void* sui::MemoryList::pop()
{
	if (_MemoryListHead == nullptr) //如果内存链表为空，则返回空
	{
		return nullptr;
	}

	void* obj = _MemoryListHead; //获取当前内存链表头指针
	_MemoryListHead = *((void**)_MemoryListHead); //将下一个对象设置为新的内存链表头指针
	return obj;
}

void sui::MemoryList::addUseSize()
{
	_useSize++;
}
void sui::MemoryList::subUseSize()
{
	_useSize--;
}

sui::MemoryList::~MemoryList()
{
	//通常无需释放，生命周期跟随进程
}

bool sui::MemoryList::empty() const
{
	return _MemoryListHead == nullptr;
}

int sui::MemoryList::maxSize() const
{
	return _maxSize;
}

int sui::MemoryList::useSize() const
{
	return _useSize;
}

void sui::MemoryList::setMaxSize(int size)
{
	_maxSize = size;
}

void sui::MemoryList::getCount(size_t * out)
{
	//进行指针递归查找
	if (_MemoryListHead == nullptr)
	{
		*out = 0;
		return;
	}

	{
		*out = 0; //至少有一个内存块
		void* obj = _MemoryListHead;
		while (obj != nullptr)
		{
			*out += 1;
			obj = *((void**)obj);
		}
	}
}