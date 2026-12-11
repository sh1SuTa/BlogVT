#pragma once

#include"Asm.h"

#define VMM_STACK_SIZE 10*PAGE_SIZE

EXTERN_C Eptp EptP;
EXTERN_C PCHAR EptMem;
EXTERN_C BOOLEAN UseEpt;
EXTERN_C BOOLEAN InitEpt();
EXTERN_C EptCommonEntry* GetPteByPhyAddr(ULONG_PTR addr);
_IRQL_requires_max_(DISPATCH_LEVEL)
void* __cdecl operator new(size_t size);

_IRQL_requires_max_(DISPATCH_LEVEL)
void __cdecl operator delete(void* p, SIZE_T size);
class TinyVT
{
public:
	int index;
	BOOLEAN isEnable;

	TinyVT(int index);
	~TinyVT();
	BOOLEAN StartVT();
private:
	BOOLEAN ExecuteVMXON();
	BOOLEAN InitVMCS(PVOID guestStack, PVOID guestResumeRip);

	ULONG_PTR VMX_Region;
	ULONG_PTR VMCS_Region;
	ULONG_PTR MsrBitmap;
	PCHAR VmmStack;
};

extern TinyVT* AllVT[16] ;
//用于获取C++对象成员函数地址
typedef union
{
	PVOID addr;
	BOOLEAN(TinyVT::* fun)(PVOID, PVOID);
} FunAddr;