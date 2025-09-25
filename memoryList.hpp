#pragma once
#include <assert.h>

namespace sui
{
	//内存链表
	class MemoryList
	{
	public:
		MemoryList();

		~MemoryList();


		//插入一个对象
		void push(void* ptr);

		//弹出一个对象
		void* pop();

		//判空
		bool empty() const;

		//获取最大内存链表长度
		int maxSize() const;
		int useSize() const;
		
		//设置最大内存链表长度
		void setMaxSize(int size);

		//对使用数量进行加减
		void addUseSize();
		void subUseSize();

		//查找链表数量
		void getCount(size_t* out);  //时间复杂度O(n), 后续替换专门存储位

	private:
		void* _MemoryListHead; //内存链表头指针
		int _maxSize; //最大内存链表长度  以1为基准，后续根据实际情况动态增加
		int _useSize; //当前内存链表被使用的数量
	};
}