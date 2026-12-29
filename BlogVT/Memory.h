#pragma once
#include"def.h"
typedef enum SYSTEM_INFORMATION_CLASS {
    SystemBasicInformation,
    SystemProcessorInformation,
    SystemPerformanceInformation,
    SystemTimeOfDayInfomation,
    SystemPathInfomation,
    SystemProcessInformation,
    SystemCallCountInfomation,
    SystemDeviceInformation,
    SystemProcessorPerformanceInformation,
    SystemFlagsInformation,
    SystemCallTimeInformation,
    SystemModuleInfomation = 0x0B,
}SYSTEM_INFORMATION_CLASS, * PSYSTEM_INFORMATION_CLASS;

typedef struct _RTL_PROCESS_MODULE_INFORMATION {
    HANDLE Section;
    PVOID MappendBase;
    PVOID ImageBase;
    ULONG ImageSize;
    ULONG Flags;
    USHORT LoadOrderIndex;
    USHORT InitOrderIndex;
    USHORT LoadCount;
    USHORT OffsetToFileName;
    UCHAR FullPathName[256];
}PTL_PROCESS_MODULE_INFORMATION, * PRTL_PROCESS_MODULE_INFORMATION;
//定义模块结构体
typedef struct _RTL_PROCESS_MODULE {
    ULONG NumberOfModules;
    PTL_PROCESS_MODULE_INFORMATION Modules[1];
}PTL_PROCESS_MODULE, * PRTL_PROCESS_MODULES;
typedef struct _PEB_LDR_DATA {
    ULONG Length;
    BOOLEAN Initialized;
    PVOID SsHandle;
    LIST_ENTRY ModuleListLoadOrder;
    LIST_ENTRY ModuleListMemoryOrder;
    LIST_ENTRY ModuleListInitOrder;
}PEB_LDR_DATA, * PPEB_LDR_DATA;
typedef struct _RTL_USER_PROCESS_PARAMETERS {
    UCHAR Reserved1[16];
    PVOID Reserved2[10];
    UNICODE_STRING ImagePathName;
    UNICODE_STRING CommandLine;
}RTL_USER_PROCESS_PARAMETERS, * PRTL_USER_PROCESS_PARAMETERS;
typedef void(_stdcall* PPS_POST_PROCESS_INIT_ROUTINE)(void);
typedef struct _PEB {
    UCHAR Reserved1[2];
    UCHAR BeingDebbugged;
    UCHAR Reserved2[1];
    PVOID Reserved3[2];
    PPEB_LDR_DATA Ldr;
    PRTL_USER_PROCESS_PARAMETERS ProcessParameters;
    PVOID Reserved4[3];
    PVOID AtlThunkSListPtr;
    PVOID Reserved5;
    ULONG Reserved6;
    PVOID Reserved7;
    ULONG Reserved8;
    ULONG AtlThunkSListPtr32;
    PVOID Reserved9[45];
    UCHAR Reserved10[96];
    PPS_POST_PROCESS_INIT_ROUTINE PostProcessInitRoutine;
    UCHAR Reserved11[128];
    PVOID Reserved12[1];
    ULONG SessionId;
}PEB, * PPEB;
typedef struct _LDR_DATA_TABLE_ENTRY {
    LIST_ENTRY InLoadOrderModuleList;
    LIST_ENTRY InMemoryOrderModuleList;
    LIST_ENTRY InInitializationOrderModuleList;
    PVOID DllBase;
    PVOID EntryPoint;
    ULONG SizeOfImage;
    UNICODE_STRING FullDllName;
    UNICODE_STRING BaseDllName;
    ULONG Flags;
    USHORT LoadCount;
    USHORT TlsIndex;
    LIST_ENTRY HashLinks;
    PVOID SectionPointer;
    ULONG CheckSum;
    ULONG TimeDateStamp;
}LDR_DATA_TABLE_ENTRY, * PLDR_DATA_TABLE_ENTRY;
EXTERN_C PVOID get_system_module_export(const char* module_name, LPCSTR routine_name);
EXTERN_C BOOLEAN write_to_read_only_memory(void* 目标位置, void* 写入的数据, ULONG 写入大小);
EXTERN_C ULONG64 get_module_base_x64(PEPROCESS proc, UNICODE_STRING module_name);
EXTERN_C BOOLEAN write_kernel_memory(HANDLE pid, uintptr_t address, void* buffer, SIZE_T size);
/**
 *
 *
 * @param[in]  process  目标进程的 EPROCESS 对象。
 * @param[in]  address  目标进程中的虚拟地址。
 * @param[in]  buffer   待写入的数据缓冲区。
 * @param[in]  size     需要写入的字节数。
 * @param[out] written  实际完成写入的字节数。
 *
 *
 *
 */
EXTERN_C NTSTATUS writeprocessmemory(PEPROCESS process, PVOID address, PVOID buffer, SIZE_T size, SIZE_T* written);
EXTERN_C NTSTATUS readprocessmemory(PEPROCESS process, PVOID address, PVOID buffer, SIZE_T size);