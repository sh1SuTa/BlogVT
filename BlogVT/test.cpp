#include"EptHOOK.h"
#include"Memory.h"
#include"KernelInlineHook.h"
#include"game.h"
typedef NTSTATUS(*pNtOpenProcess)(
	PHANDLE            ProcessHandle,
	ACCESS_MASK        DesiredAccess,
	POBJECT_ATTRIBUTES ObjectAttributes,
	PCLIENT_ID         ClientId
	);
typedef NTSTATUS (*pNtCreateSection)(
	PHANDLE SectionHandle,
	ACCESS_MASK DesiredAccess,
	POBJECT_ATTRIBUTES ObjectAttributes,
	PLARGE_INTEGER MaximumSize,
	ULONG SectionPageProtection,
	ULONG AllocationAttributes,
	HANDLE FileHandle
);
// 直接 &NtCreateSection 就是地址
typedef ULONG (*pRtlWalkFrameChain)(
	_Out_writes_(Count - (Flags >> RTL_STACK_WALKING_MODE_FRAMES_TO_SKIP_SHIFT)) PVOID* Callers,
	_In_ ULONG Count,
	_In_ ULONG Flags
);
pNtOpenProcess OriginalNtOpenProcess = NULL;
pNtCreateSection OriginalNtCreateSection = NULL;
pRtlWalkFrameChain OriginalRtlWalkFrameChain = NULL;
int index = 0;

//代理函数
NTSTATUS MyNtOpenProcess(
	PHANDLE            ProcessHandle,
	ACCESS_MASK        DesiredAccess,
	POBJECT_ATTRIBUTES ObjectAttributes,
	PCLIENT_ID         ClientId
)
{
	if ((index % 100) == 0) {
		Log("HOOK NtOpenProcess 调用次数: %d", index);
	}
	index++;
	return OriginalNtOpenProcess(ProcessHandle, DesiredAccess, ObjectAttributes, ClientId);
}


NTSTATUS MyNtCreateSection( OUT	PHANDLE SectionHandle,
	ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes,
	PLARGE_INTEGER MaximumSize, ULONG SectionPageProtection,
	ULONG AllocationAttributes, HANDLE FileHandle)
{
	if (FileHandle==NULL)
	{

		return OriginalNtCreateSection(SectionHandle, DesiredAccess, ObjectAttributes, MaximumSize, SectionPageProtection, AllocationAttributes, FileHandle);
	}
	

	
	
	
	
	PEPROCESS Process = PsGetCurrentProcess(); // 或 IoGetCurrentProcess()
	PUCHAR ImageName = PsGetProcessImageFileName(Process);
	if (ImageName != nullptr &&
		_strnicmp((const char*)ImageName, "cs2.exe", 7) == 0)
	{
		game::g_ProcessId = PsGetProcessId(Process);
		Log("cs2.exe pid is %llu", (ULONG64)game::g_ProcessId);
		PFILE_OBJECT fileObject = nullptr;
		NTSTATUS status = ObReferenceObjectByHandle(
			FileHandle,
			FILE_READ_ATTRIBUTES,
			*IoFileObjectType,
			ExGetPreviousMode(),
			(PVOID*)&fileObject,
			nullptr
		);
		if (!NT_SUCCESS(status)) {
			return OriginalNtCreateSection(SectionHandle, DesiredAccess, ObjectAttributes, MaximumSize, SectionPageProtection, AllocationAttributes, FileHandle);
		}
		// ImageName 是不保证以 null 结尾的定长字符数组，需用 %.*s 或手动截断
		//Log(" 调用进程: %.*s (PID: %llu)\n", 15, ImageName, (ULONG64)PsGetProcessId(Process));
		POBJECT_NAME_INFORMATION nameInfo = nullptr;
		status = IoQueryFileDosDeviceName(fileObject, &nameInfo);

		ObDereferenceObject(fileObject);
		if (!NT_SUCCESS(status))
		{
			return OriginalNtCreateSection(SectionHandle, DesiredAccess, ObjectAttributes, MaximumSize, SectionPageProtection, AllocationAttributes, FileHandle);
		}
		
		// 只有成功取得的有效分配才释放
		if (nameInfo != nullptr)
		{
			ExFreePool(nameInfo);
		}
	}

	//Log("HOOK NtCreateSection：SectionHandle=%p，DesiredAccess=%lu，ObjectAttributes=%p", SectionHandle, (ULONG)DesiredAccess, ObjectAttributes);
	//Log("MaximumSize=%p,SectionPageProtection=%lu,AllocationAttributes=%lu,FileHandle=%p", MaximumSize, SectionPageProtection, AllocationAttributes, FileHandle);
	
	

	return OriginalNtCreateSection(SectionHandle, DesiredAccess, ObjectAttributes, MaximumSize, SectionPageProtection, AllocationAttributes, FileHandle);
}
ULONG MyRtlWalkFrameChain(
	_Out_writes_(Count - (Flags >> RTL_STACK_WALKING_MODE_FRAMES_TO_SKIP_SHIFT)) PVOID* Callers,
	_In_ ULONG Count,
	_In_ ULONG Flags
) {
	ULONG Frames = OriginalRtlWalkFrameChain(Callers, Count, Flags);
	ULONG Current = 0;
	if (Frames) {
		while (MmIsAddressValid(Callers)) {
			//if( *(ULONG64*)Callers >= driver_start && *(ULONG64*)Callers <= driver_end)
			{
				memset(Callers, 0, sizeof(PVOID) * (Frames - Current));
				return Current;
			}/*
			++Current;
			++Callers;
			if(Current >= Frames)
			{
				return Frames;
			}*/
		}
	}
	return Frames;
}
//测试HOOK NtOpenProcess
//EptHOOK(原函数地址, 代理函数地址)
EXTERN_C VOID HookTest()
{
	//OriginalNtOpenProcess = (pNtOpenProcess)EptHOOK(GetSsdtFunAddr(38), MyNtOpenProcess);
	PVOID function = get_system_module_export("\\SystemRoot\\System32\\drivers\\dxgkrnl.sys", "NtDxgkGetTrackedWorkloadStatistics");
	if (!function)
	{
		LogErr("获取函数NtDxgkGetTrackedWorkloadStatistics失败\n");
		return ;
	}
	EptHOOK_NoJumpOriginal((ULONG_PTR)function, hook_handler);
	OriginalNtCreateSection = (pNtCreateSection)EptHOOK((ULONG_PTR)NtCreateSection, MyNtCreateSection);
	//OriginalNtCreateSection = (pNtCreateSection)EptHOOK((ULONG_PTR)PspExitProcess, MyNtCreateSection);
	//OriginalRtlWalkFrameChain = (pRtlWalkFrameChain)EptHOOK((ULONG_PTR)RtlWalkFrameChain, MyRtlWalkFrameChain);
}
