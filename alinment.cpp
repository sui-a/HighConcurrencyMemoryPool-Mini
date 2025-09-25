#include "alinment.hpp"


/*
向上对齐算法
(a + b - 1) & (~(b - 1)) //向上对齐到b的倍数  注：b必须为2的倍数
46 8
46  0000 0000 0000 0000 0000 0000 0010 1110
8   0000 0000 0000 0000 0000 0000 0000 1000

a = 46
b = 8
a + b - 1 = 53
a + b - 1 = 0000 0000 0000 0000 0000 0000 0011 0101
~(b - 1) =  1111 1111 1111 1111 1111 1111 1111 1000
(a + b - 1) & ~(b - 1) = 0000 0000 0000 0000 0000 0000 0011 0000 = 48
*/


int sui::memoryAlignment::isInRange(const size_t size)
{
	if (size <= 128)
	{
		return _isInRange(size, 8); // [0, 15]
	} 
	else if (size <= 1024)
	{
		return 16 + _isInRange(size - 128, 16); // [16, 16 + 55]
	}
	else if (size <= 8192)
	{           
		return 72 + _isInRange(size - 1024, 128); // [72, 72 + 55]
	}
	else if (size <= 65536)
	{
		return 128 + _isInRange(size - 8192, 1024);  //[128, 128 + 55]
	}
	else if (size <= 262144) //[184, 184 + 23]
	{
		return 184 + _isInRange(size - 65536, 8192);
	}
	else
	{
		return -1;
	}
}

int sui::memoryAlignment::_isInRange(const size_t size, const size_t alignment)
{
	return (int)(size / alignment) - (size % alignment == 0 ? 1 : 0);
}

int sui::memoryAlignment::pourMmap(const int _mmap)
{
	int a = 0;
	if (_mmap < 16)
	{
		a = 8 + _mmap * 8;
	}
	else if (_mmap < 72)
	{
		a = 128 + (_mmap - 15) * 16;
	}
	else if (_mmap < 128)
	{
		a = 1024 + (_mmap - 71) * 128;
	}
	else if (_mmap < 184)
	{		
		a = 8192 + (_mmap - 127) * 1024;
	}
	else if (_mmap < 208)
	{
		a = 65536 + (_mmap - 183) * 8192;
	}
	else
	{
		a = -1;
	}	return a;
}


size_t sui::pageAlignment::getPageNum(const int mmap)
{
	size_t size = sui::memoryAlignment::pourMmap(mmap); //获得单个对象的大小

	int num = 262144 / (sui::memoryAlignment::pourMmap(mmap));
	if (num < 2) num = 2;
	else if (num > 512) num = 512; //限制申请数量在2到512之间

	//申请字节数量
	int nPage = num * size;
	nPage >>= PageShifet; //切换成页来表示，并向上对齐到至少一页大小
	if (nPage == 0)
	{
		nPage = 1; //至少申请一页
	}
	return nPage;
}