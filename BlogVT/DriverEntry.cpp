#pragma once
#include"TinyVT.h"
#include"EptHOOK.h"
#include"CheckUtil.h"
#include"DebugInfo.h"
#include"CPU.h"
#include"EPT.h"
#include"KernelInlineHook.h"
#include"util.h"
#include"cheat.h"
#include<Ndis.h>


void* __cdecl operator new(size_t, void* p) noexcept { return p; }
void __cdecl operator delete(void*, void*) noexcept {}
EXTERN_C VOID LoadVT(_In_ struct _KDPC* Dpc,
	_In_opt_ PVOID DeferredContext,
	_In_opt_ PVOID SystemArgument1,
	_In_opt_ PVOID SystemArgument2
)
{
	UNREFERENCED_PARAMETER(Dpc);
	UNREFERENCED_PARAMETER(DeferredContext);

	//获取当前CPU核心的号数
	ULONG index = KeGetCurrentProcessorIndex();
	BOOLEAN b = checkWait_for_SIPI();
	if (b==0)
	{
		Log("CPU%d 不支持Wait_for_SIPI", index);
		goto done;
	}

	
	ULONG64 capability = __readmsr(MsrVmxProcBasedCtls2);

	ULONG32 allowed1 = (ULONG32)(capability >> 32);

	Log("Unrestricted Guest allowed: %d",
		(allowed1 & (1 << 7)) != 0);
	
	if (CheckVTSupport() && CheckVTEnable())
	{
		//非分页内存，DISPATCH_LEVEL等级下访问分页内存可能触发缺页异常IRQL_NOT_LESS_OR_EQUAL
		TinyVT* tinyVt = (TinyVT*)ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(TinyVT), 'tVTp');
		if (tinyVt == NULL) {
			Log("[CPU:%d]ExAllocatePoolWithTag 失败", index);
			goto done;
		}
		RtlZeroMemory(tinyVt, sizeof(TinyVT));
		// placement new：在已分配内存上构造，不分配新内存
		new (tinyVt) TinyVT(index);
		if (tinyVt->StartVT()) {
			AllVT[index] = tinyVt;
			Log("[CPU:%d]启动VT成功", index);
		}
		else {
			LogErr("[CPU:%d]启动VT失败",index);
		}
		
	}
	else {
		Log("[CPU:%d]不支持虚拟化", index);
	}
done:
	NT_ASSERT(SystemArgument1 != NULL);
	NT_ASSERT(SystemArgument2 != NULL);
	KeSignalCallDpcSynchronize(SystemArgument2);
	KeSignalCallDpcDone(SystemArgument1);
}






EXTERN_C VOID HookTest();
ULONG64 g_SystemHostCr3 = 0;
ULONG64 g_SystemHostCr4 = 0;
EXTERN_C VOID function_INVEPT(_In_ struct _KDPC* Dpc,_In_opt_ PVOID DeferredContext,
	_In_opt_ PVOID SystemArgument1,_In_opt_ PVOID SystemArgument2
) {
	AsmVmxCall(Call_INVEPT, 0);
	UNREFERENCED_PARAMETER(Dpc);
	UNREFERENCED_PARAMETER(DeferredContext);
	if (SystemArgument1 == NULL || SystemArgument2 == NULL) {
		LogErr("SystemArgument参数为空");
		return;
	}
	KeSignalCallDpcSynchronize(SystemArgument2);
	KeSignalCallDpcDone(SystemArgument1);
}
#ifndef DBG
EXTERN_C
#endif
NTSTATUS DriverEntry(_In_opt_ PDRIVER_OBJECT driver, _In_opt_  PUNICODE_STRING  path)
{

	UNREFERENCED_PARAMETER(path);
	UNREFERENCED_PARAMETER(driver);
	if (isHaveHypervisor()) {
		return STATUS_UNSUCCESSFUL;
	}
	if (supIsLA57Enabled()) {
		LogErr("不支持5级分页");
		return STATUS_NOT_IMPLEMENTED;

	}
	PEPROCESS systemProcess = nullptr;
	NTSTATUS status = PsLookupProcessByProcessId(	(HANDLE)4,&systemProcess
	);
	if (!NT_SUCCESS(status)) {

		Log("PsLookupProcessByProcessId失败!");

		return status;
	}
	KAPC_STATE apcState = {};
	//避免调用__readcr3()时，导致获取的CR3为kdmappper进程空间的CR3，而不是System进程的CR3
	KeStackAttachProcess(systemProcess, &apcState);
	g_SystemHostCr3 = __readcr3();
	g_SystemHostCr4 = __readcr4();
	KeUnstackDetachProcess(&apcState);

	ObDereferenceObject(systemProcess);

	Log("System Host CR3=%llX CR4=%llX", g_SystemHostCr3, g_SystemHostCr4);

	if (!CheckVTSupport()) {
		LogErr("当前CPU不支持VT，无法开启后续操作！");
		return STATUS_HV_NX_NOT_DETECTED;
	}
	if (!InitLargePages()) {//开启HVCI 拦截了 MSR 读取，会蓝屏参数1：0Xc0000096
		UseEpt = FALSE;
		Log("Ept初始化失败!");
		return STATUS_SEVERITY_ERROR;
	}
	KeGenericCallDpc(LoadVT, NULL);

	//等一下所有核心加载完VT，回到GUEST模式再继续执行
	NdisStallExecution(50);
	HookTest();
	Log("驱动加载");
	KeGenericCallDpc(function_INVEPT, NULL);
	status = 	PsSetLoadImageNotifyRoutine(ImageLoadNotify);
	
	return status;
}

