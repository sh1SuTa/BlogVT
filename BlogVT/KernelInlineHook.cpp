#pragma once
#include"def.h"
#include"Memory.h"
#include"KernelInlineHook.h"
#include"TinyVT.h"
#include"EptHook.h"
#include<Ndis.h>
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
EXTERN_C VOID UnloadVT(
	_In_ struct _KDPC* Dpc,_In_opt_ PVOID DeferredContext,
	_In_opt_ PVOID SystemArgument1,_In_opt_ PVOID SystemArgument2)
{
	UNREFERENCED_PARAMETER(Dpc);
	UNREFERENCED_PARAMETER(DeferredContext);

	int index = KeGetCurrentProcessorIndex();

	if (AllVT[index] && AllVT[index]->isEnable) {
		AsmVmxCall(CallExitVT, NULL);
	}

	if (AllVT[index]) {
		delete AllVT[index];
		AllVT[index] = NULL;
	}
	Log("[CPU:%d]VT已退出", index);
	NT_ASSERT(SystemArgument1 != NULL);
	NT_ASSERT(SystemArgument2 != NULL);
	KeSignalCallDpcSynchronize(SystemArgument2);
	KeSignalCallDpcDone(SystemArgument1);
}
BOOLEAN call_kernel_function(void* kernel_function_address) {
	PVOID function = get_system_module_export("\\SystemRoot\\System32\\drivers\\dxgkrnl.sys", "NtDxgkGetTrackedWorkloadStatistics");
	if (!function)
	{
		LogErr("获取函数NtDxgkGetTrackedWorkloadStatistics失败\n");
		return FALSE;
	}
	UCHAR orig[] = { 0x00,0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	//内存区域的内容清零
	RtlSecureZeroMemory(&orig, sizeof(orig));
	UCHAR shell_code[] = { 0x48,0xb8 };//mov rax,xxx
	memcpy((PVOID)(ULONG_PTR)orig, &shell_code, sizeof(shell_code));
	uintptr_t hook_address = (uintptr_t)(kernel_function_address);
	memcpy((PVOID)((ULONG_PTR)orig + sizeof(shell_code)), &hook_address, sizeof(void*));
	UCHAR shell_code_end[] = { 0xff,0xe0 };//jmp rax
	memcpy((PVOID)((ULONG_PTR)orig + sizeof(shell_code) + sizeof(void*)), &shell_code_end, sizeof(shell_code_end));
	write_to_read_only_memory(function, &orig, sizeof(orig));
	Log("HOOK NtDxgkGetTrackedWorkloadStatistics Succeeded");
	return TRUE;
}

NTSTATUS hook_handler(PVOID called_param) {
	Log("hook_handler called");
	NULL_MEMORY* instructions = (NULL_MEMORY*)called_param;
	//TODO 建议使用PsGetCurrentProcess()判断用户态虚拟地址能不能安全访问，以及IRQL
	switch (instructions->reqCode)
	{
	case Req_base: {
		//将一个 C 风格字符串（const char*）初始化为 ANSI_STRING 结构体
		ANSI_STRING AS;
		UNICODE_STRING ModuleName;
		RtlInitAnsiString(&AS, instructions->module_name);
		//将从用户空间获取的 ASCII 字符串转换为内核模式中使用的 Unicode 字符串
		RtlAnsiStringToUnicodeString(&ModuleName, &AS, TRUE);

		PEPROCESS process;
		PsLookupProcessByProcessId((HANDLE)instructions->pid, &process);

		ULONG64 base_address64 = get_module_base_x64(process, ModuleName);
		if (base_address64 == 0)
		{
			LogErr(" 请求模块的基地址为空\n");
		}
		instructions->base_address = base_address64;
		RtlFreeUnicodeString(&ModuleName);
		ObDereferenceObject(process);
		break;
	}
	case Attach_Write: {
		//检查是否在有效内存，防止蓝屏
		if (instructions->address < 0x7fffffffffff && instructions->address >0) {
			PVOID kernelBuff = ExAllocatePool2(POOL_FLAG_NON_PAGED, instructions->size,0);
			if (kernelBuff == 0) {
				return STATUS_UNSUCCESSFUL;
			}
			//接下来KeStackAttachProcess时，用户空间的内存可能无法访问，所以需要先复制到内核空间
			memcpy(kernelBuff, instructions->buffer_address, instructions->size);

			write_kernel_memory((HANDLE)instructions->pid, instructions->address, kernelBuff, instructions->size);
			ExFreePool(kernelBuff);
		}
		break;
	}
	case Write: {
		PEPROCESS source_process = NULL;
		NTSTATUS status = PsLookupProcessByProcessId((HANDLE)instructions->pid, &source_process);
		if (status != STATUS_SUCCESS) return STATUS_UNSUCCESSFUL;
		size_t memsize = 0;

		if (!NT_SUCCESS(writeprocessmemory(source_process, (void*)instructions->address, (void*)instructions->buffer_address, instructions->size, &memsize)))
			return STATUS_UNSUCCESSFUL;

		ObDereferenceObject(source_process);
		break;
	}
	case Close_VT: {
		DestroyEptHook();
		//延时等一下销毁完毕
		NdisStallExecution(50);

		KeGenericCallDpc(UnloadVT, NULL);
		//延时等一下VT退出完毕
		NdisStallExecution(50);
		if (EptMem) {
			kfree(EptMem);
			EptMem = 0;
		}

		Log("驱动卸载");
		break;
	}
	default:
		break;
	}
	

	
	return STATUS_SUCCESS;
}