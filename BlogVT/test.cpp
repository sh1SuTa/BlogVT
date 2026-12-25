#include"EptHOOK.h"
#include"Memory.h"
#include"KernelInlineHook.h"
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

pNtOpenProcess OriginalNtOpenProcess = NULL;
pNtCreateSection OriginalNtCreateSection = NULL;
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
	ULONG AllocationAttributes, HANDLE FileHandle
)
{
	Log("HOOK NtCreateSection：SectionHandle=%p，DesiredAccess=%lu，ObjectAttributes=%p", SectionHandle, (ULONG)DesiredAccess,ObjectAttributes);
	Log("HOOK NtCreateSection：MaximumSize=%p,SectionPageProtection=%lu,AllocationAttributes=%lu,FileHandle=%p", MaximumSize, SectionPageProtection, AllocationAttributes, FileHandle);
	PEPROCESS Process = PsGetCurrentProcess(); // 或 IoGetCurrentProcess()
	PUCHAR ImageName = PsGetProcessImageFileName(Process);
	// ImageName 是不保证以 null 结尾的定长字符数组，需用 %.*s 或手动截断
	Log("[NtCreateSection] 调用进程: %.*s (PID: %LLu)\n",
		15, ImageName, (ULONG64)PsGetProcessId(Process));
	return OriginalNtCreateSection(SectionHandle, DesiredAccess, ObjectAttributes, MaximumSize, SectionPageProtection, AllocationAttributes, FileHandle);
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
}
