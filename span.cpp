#include "span.hpp"


void sui::spanInit(span* dat)
{
	dat->_left = nullptr;
	dat->_right = nullptr;
	dat->_number = 0;
	dat->_useCount = 0;
	dat->_freeMemory = nullptr;
	dat->_next = nullptr;
	dat->_prev = nullptr;
	dat->_used = false;
}

int sui::spanSplit(span* dat, int splitSize)
{
	//切割并存入空闲列表中
	void* memoryPtr = (void*)((char*)(dat->_end) - splitSize);  //寻找末尾节点，在memoryFree进行头插
	int a = 0;

	while (memoryPtr >= dat->_start)
	{
		//如果小于管理范围则直接退出

		//进行头插，将内存块插入到空闲列表中
		*((void**)memoryPtr) = dat->_freeMemory;  //将当前的空闲块指向上一个空闲块
		dat->_freeMemory = memoryPtr;

		memoryPtr = (void*)((char*)memoryPtr - splitSize);  //向前移动splitSize大小
		a++;
	}
	return a;
}

sui::spanList::spanList()
{
	_list = &_head;
	_list->_left = _list->_right = _list;  //形成自循环
}

sui::span* sui::spanList::begin()
{
	return _list->_right;
}
sui::span* sui::spanList::end()
{
	return _list;
}

void sui::spanList::insert(span* pos, span* dat)
{
	{
		//其中一个为空直接中断
		assert(pos);
		assert(dat);
		assert(pos != dat);
	}
	dat->_left = pos;
	dat->_right = pos->_right;
	pos->_right->_left = dat;
	pos->_right = dat;
}

void sui::spanList::spDelete(span* dat)
{
	{
		//为空或者为头节点直接中断
		assert(dat);
		assert(dat != _list);
	}
	dat->_left->_right = dat->_right;
	dat->_right->_left = dat->_left;
	dat->_left = dat->_right = dat;
}

void sui::spanList::_push(span* pos)
{
	if(pos == nullptr)
	{
		return;
	}

	pos->_right = _list->_right;
	_list->_right->_left = pos;
	pos->_left = _list;
	_list->_right = pos;
}

void sui::spanList::push(span* pos)
{
	_push(pos);
}

sui::span* sui::spanList::findFreeSpan()
{
	if(_list->_right == _list)  //没有有效span
	{
		return nullptr;
	}
	span* jud = nullptr;
	//循环查找本地span
	for (auto item = begin(); item != end(); item = item->_right)
	{
		if (item == jud)
		{
			//检测死循环
			return nullptr;
		}
		if(jud == nullptr)
		{
			jud = item;
		}
		if (item->_freeMemory != nullptr)
		{
			//只要有空闲块就返回 具体申请几个有上层处理
			return item;
		}
	}

	//走到这里说明本地没有空闲span了 由上层主动申请
	return nullptr;
}

sui::span* sui::spanList::spanExist()
{
	if (_list->_right == _list)  //没有span
	{
		return nullptr;
	}
	//直接返回一个span
	if (_list->_right == _list)  //再次判断
	{
		return nullptr;
	}
	span* dat = _list->_right;
	dat->_left->_right = dat->_right;
	dat->_right->_left = dat->_left;
	dat->_left = dat->_right = dat;
	return dat;
}


void sui::spanList::lock()
{
	_mtx.lock();
}
void sui::spanList::unlock()
{
	_mtx.unlock();
}

