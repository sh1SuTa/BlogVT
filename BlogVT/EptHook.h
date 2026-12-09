#pragma once
#include"TinyVT.h"

//用于保存HOOK信息的双向链表
typedef struct _EptHookInfo
{
	ULONG_PTR RealPagePhyAddr;//原函数所在页的GUEST物理地址

	ULONG_PTR FakePagePhyAddr;
	ULONG_PTR FakePageVaAddr;

	ULONG_PTR OriginalFunAddr;//原函数的虚拟地址
	ULONG_PTR OriginalFunHeadCode;
	ULONG_PTR PT_Virtual;

	LIST_ENTRY list;
} EptHookInfo, * PEptHookInfo;

// SSDT的结构
typedef struct _SYSTEM_SERVICE_TABLE {
	PLONG  		ServiceTableBase;
	PVOID  		ServiceCounterTableBase;
	ULONGLONG  	NumberOfServices;
	PVOID  		ParamTableBase;
} SYSTEM_SERVICE_TABLE, * PSYSTEM_SERVICE_TABLE;


extern PSYSTEM_SERVICE_TABLE SsdtAddr;

//获取SSDT
UINT64 GetSSDT();
//通过SSDT得到函数地址
UINT64 GetSsdtFunAddr(ULONG dwIndex);

//通过物理地址得到HOOK信息
PEptHookInfo GetHookInfoByPA(ULONG_PTR physAddr);
//通过函数虚拟地址得到HOOK信息
PEptHookInfo GetHookInfoByFunAddr(ULONG_PTR vaAddr);
//只建议HOOK具有更长的生命周期内核态地址
PVOID EptHOOK(ULONG_PTR FunAddr, PVOID FakeAddr);
BOOLEAN EptHOOK_NoJumpOriginal(ULONG_PTR FunAddr, PVOID FakeFun);
VOID EptUnHOOK(ULONG_PTR FunAddr);
VOID DestroyEptHook();