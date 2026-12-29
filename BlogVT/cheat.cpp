#include"def.h"
#include"Memory.h"
void radarCheat(PEPROCESS process) {
	//获取client.dll模块基址
	static ULONG64 client_base = get_module_base_x64(process, RTL_CONSTANT_STRING(L"client.dll"));
	readprocessmemory(process, (PVOID)client_base, NULL, 8);
}