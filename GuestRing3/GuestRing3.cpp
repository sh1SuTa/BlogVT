// GuestRing3.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include <iostream>
#include"UserVmcall.h"
enum NULL_MEMORY_REQ
{
	READ, Attach_Write, Write,
	Req_base, Draw_box, Close_VT
};
typedef struct _NULL_MEMORY {

	void* buffer_address;//要写入的值
	UINT_PTR address;//目标虚拟地址
	ULONGLONG size;
	ULONG pid;//目标进程的PID
	enum NULL_MEMORY_REQ reqCode;				//请求功能
	int r, g, b, x, y, w, h, t;
	void* output;//返回的值
	const char* module_name;
	ULONG64 base_address;
}NULL_MEMORY;

template<typename ...Arg>
void call_hook(const Arg ... args) {
	HMODULE hModule = LoadLibrary(L"win32u.dll");


	if (hModule == NULL)
	{
		printf("加载 win32u.dll 失败\n");
		return;
	}
	//获取该库中名为 NtQueryCompositionSurfaceStatistics 的函数的地址
	void* hooked_func = GetProcAddress(hModule, "NtDxgkGetTrackedWorkloadStatistics");
	if (hooked_func == NULL) {
		printf("获取win32u.dll的NtDxgkGetTrackedWorkloadStatistics失败\n");
	}
	//将 hooked_func 转换为具有特定签名的函数指针,规定了函数的返回类型、参数类型和调用约定。
	auto func = static_cast<uint64_t(_stdcall*)(Arg...)>(hooked_func);
	if (func == NULL)
	{
		printf("函数指针获取失败\n");
	}
	//std::cout << "函数指针:" << func << std::endl;
	func(args ...);
}
int main()
{
	NULL_MEMORY  nm = { .reqCode=Close_VT};
	call_hook(&nm);
	printf("done !");
	return 0;
}

