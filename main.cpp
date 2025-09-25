#include "Common.hpp"
#include <thread>
#include "centralCache.hpp"
#include "ThreadCache.hpp"
#include <windows.h>


HANDLE mainMutex;
const wchar_t* ENV_VAR_NAME = L"MY_SHARED_COUNTER";

DWORD WINAPI work(LPVOID lpParam)
{
	int z = 1;
	while (z--)
	{
		int i = 999;
		void* buffer[1000];
		size_t  size[1000];
		memset(buffer, 0, sizeof(void*) * 1000);
		while (i >= 0)
		{
			size[i] = rand() % 262144 + 1;
			buffer[i] = (void*)threadCache.applySpace(size[i]);
			i--;
		}
		//Sleep(20000);
		//循环释放
		std::cout << "开始释放内存" << std::endl;
		
		i = 999;
		while (i >= 0)
		{
			threadCache.freeSpace((void*)(buffer[i]), size[i]);
			i--;
		}
	}
	return 0;
}


DWORD WINAPI work2(LPVOID lpParam)
{
	int z = 1;
	while (z--)
	{
		int i = 99999;
		void* buffer[100000];
		size_t  size[100000];
		memset(buffer, 0, sizeof(void*) * 100000);
		while (i >= 0)
		{
			size[i] = rand() % 262144 + 1;
			buffer[i] = (void*)malloc(size[i]);
			i--;
		}
		//Sleep(20000);
		//循环释放
		std::cout << "开始释放内存" << std::endl;
		
		i = 99999;
		while (i >= 0)
		{
			free(buffer[i]);
			i--;
		}
	}
	return 0;
}

//定义回调函数

int main()
{
	//初始化锁和环境变量
	mainMutex = CreateMutexW(NULL, FALSE, L"Global\\MyEnvVarMutex");
	if (GetEnvironmentVariableW(ENV_VAR_NAME, NULL, 0) == 0 &&
		GetLastError() == ERROR_ENVVAR_NOT_FOUND) 
	{
		SetEnvironmentVariableW(ENV_VAR_NAME, L"0");
	}

	srand((unsigned int)time(nullptr));

	int begin1 = clock();
	
	//创建线程
	HANDLE thread = CreateThread(
		NULL,
		0,
		work,
		nullptr,
		0,
		NULL
	);
	HANDLE thread2 = CreateThread(
		NULL,
		0,
		work,
		nullptr,
		0,
		NULL
	);

	HANDLE thread3 = CreateThread(
		NULL,
		0,
		work,
		nullptr,
		0,
		NULL
	);
	int z = 1;
	while(z--)
	{
		int i = 9999;
		void* buffer[10000];
		size_t  size[10000];
		memset(buffer, 0, sizeof(void*)* 10000);
		while(i >= 0)
		{
			size[i] = rand() % 262144 + 1;
			buffer[i] = (void*)threadCache.applySpace(size[i]);
			i--;
		}
		std::cout << "开始释放内存" << std::endl;
		
		//循环释放
		i = 999;
		while (i >= 0)
		{
			threadCache.freeSpace((void*)(buffer[i]), size[i]);
			i--;
		}
	}
	
	WaitForSingleObject(thread, INFINITE);
	WaitForSingleObject(thread2, INFINITE);
	WaitForSingleObject(thread3, INFINITE);
	int end11 = clock();
	
	std::cout << "线程回收成功 " << std::endl;

	/*
	int begin2 = clock();
	//创建线程
	
	HANDLE thread4 = CreateThread(
		NULL,
		0,
		work2,
		nullptr,
		0,
		NULL
	);
	HANDLE thread5 = CreateThread(
		NULL,
		0,
		work2,
		nullptr,
		0,
		NULL
	);

	HANDLE thread6 = CreateThread(
		NULL,
		0,
		work2,
		nullptr,
		0,
		NULL
	);

	z = 1;
	while (z--)
	{
		int i = 99999;
		void* buffer[100000];
		size_t  size[100000];
		memset(buffer, 0, sizeof(void*) * 100000);
		while (i >= 0)
		{
			size[i] = rand() % 262144 + 1;
			buffer[i] = (void*)malloc(size[i]);
			i--;
		}
		std::cout << "开始释放内存" << std::endl;

		//循环释放
		i = 99999;
		while (i >= 0)
		{
			free(buffer[i]);
			i--;
		}
	}

	WaitForSingleObject(thread4, INFINITE);
	WaitForSingleObject(thread5, INFINITE);
	WaitForSingleObject(thread6, INFINITE);
	int end12 = clock();*/

	std::cout << "myMalloc:" << end11 - begin1 << std::endl;
	//std::cout << "malloc:" << end12 - begin2 << std::endl;

	return 0;
}