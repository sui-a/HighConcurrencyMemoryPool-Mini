#pragma once 
#include <assert.h>
#include <mutex>
#include <iostream>

//兼容不同位数的机器
#ifdef _WIN64

#define SPAN_ID unsigned long long int  //2 的64次方

#elif _WIN32

#define SPAN_ID  size_t //2 的 32次方  4字节

#endif

namespace sui
{
	//多个连续页内存的管理单元
	struct span
	{
		SPAN_ID _number = 0;  //内存页数
		size_t _applyCount = 0; //申请的轮数
		int pieceNumber = 0;  //一个span中切分的序号

		span* _left = nullptr;
		span* _right = nullptr;  //双向链表形式方释放与内存合成 -> 解决外内存碎片

		size_t _useCount = 0;  //被使用的内存量  分配计数
		void* _freeMemory = nullptr;  //自由内存链表

		//管理区域
		void* _start = nullptr;  //使用这种形式，是为了兼容后续span切割
		void* _end = nullptr;

		//页管理
		span* _next = nullptr;  //下一个span的指针
		span* _prev = nullptr;  //上一个span的指针

		//查看是否被使用
		bool _used = false;
	};

	//span 初始化
	void spanInit(span* dat);

	//span对后续内存进行切分  span指针， 切分大小
	int spanSplit(span* dat, int Splitsize);

	//span 带头双向链表
	class spanList
	{
	public:
		spanList();

		//链表插入
		void insert(span* pos, span* dat);
		//默认头插入
		void _push(span* pos);
		void push(span* pos);

		//将锁交由上层使用
		void lock();
		void unlock();

		//列表弹出一个数据
		void spDelete(span* dat);

		//寻找可用span
		span* findFreeSpan();  //输出型二级指针， 期望申请数量

		//支持迭代
		span* begin();
		span* end();

		//是否存在span。并且弹出一个span
		span* spanExist();
	private:
		//链表表头
		span _head;   //将头放入栈中，增加兼容性  也可以放入映射区中
		span* _list;
		std::mutex _mtx;
	};
}