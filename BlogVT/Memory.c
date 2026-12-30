#pragma once

#include"Memory.h"
PVOID get_system_module_base(LPCSTR module_name)
{
	ULONG bytes = 0;
	//第一次调用 获取所需的缓冲区大小，NULL表不直接获取模块信息
	NTSTATUS status = ZwQuerySystemInformation(SystemModuleInfomation, NULL, bytes, &bytes);
	if (!bytes)
	{
		return NULL;
	}
	// 表示分配的内存不会被分页确保内存一直驻留在物理内存中，分配内存所需的字节数为之前获取模块信息的字节大小，分配的内存标签为NULL
	PRTL_PROCESS_MODULES modules = (PRTL_PROCESS_MODULES)ExAllocatePoolWithTag(NonPagedPool, bytes, 0x4E554C4C);
	if (modules==0)
	{
		return NULL;
	}
	status = ZwQuerySystemInformation(SystemModuleInfomation, modules, bytes, &bytes);
	if (!NT_SUCCESS(status))
	{
		LogErr(" ZwQuerySystemInformation返回的status不为Success \n");
		ExFreePoolWithTag(modules, 0x4E554C4C);
		return NULL;
	}
	PRTL_PROCESS_MODULE_INFORMATION module = modules->Modules;
	PVOID module_base = 0, module_size = 0;




	for (ULONG i = 0; i < modules->NumberOfModules; i++)
	{
		//strstr检查第一个字符串是否包含第二个字符串的子串
		//strcmp 返回 0表示 相等
		if (strcmp((char*)module[i].FullPathName, module_name) == 0) {
			Log(" 模块名：%s\n", module[i].FullPathName);
			module_base = module[i].ImageBase;
			module_size = (PVOID)module[i].ImageSize;
			break;
		}
	}
	if (modules)
	{

		ExFreePoolWithTag(modules, 0x4E554C4C);
	}if (module_base <= NULL)
	{
		LogErr(" 模块module_base<=NULL \n");
		return NULL;
	}
	return module_base;
}
//获取导出函数地址
PVOID get_system_module_export(const char* module_name, LPCSTR routine_name)
{

	PVOID lpModule = get_system_module_base(module_name);
	if (!lpModule)
	{
		return NULL;
	}
	return RtlFindExportedRoutineByName(lpModule, routine_name);
}
BOOLEAN write_memory(void* address, void* buffer, size_t size)
{
	if (RtlCopyMemory(address, buffer, size))
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}
BOOLEAN write_to_read_only_memory(void* 目标位置, void* 写入的数据, ULONG 写入大小)
{
	//分配内存描述符（MDL）
	PMDL Mdl = IoAllocateMdl(目标位置, 写入大小, FALSE, FALSE, NULL);
	if (!Mdl)
	{
		return FALSE;
	}// 锁定内存页面
	MmProbeAndLockPages(Mdl, KernelMode, IoReadAccess);
	//将锁定的内存映射到系统空间
	PVOID Mapping = MmMapLockedPagesSpecifyCache(Mdl, KernelMode, MmNonCached, NULL, FALSE, NormalPagePriority);
	// 设置内存权限为可读写
	MmProtectMdlSystemAddress(Mdl, PAGE_READWRITE);
	write_memory(Mapping, 写入的数据, 写入大小);
	//释放
	MmUnmapLockedPages(Mapping, Mdl);
	MmUnlockPages(Mdl);
	IoFreeMdl(Mdl);
	return TRUE;
}

ULONG64 get_module_base_x64(PEPROCESS proc, UNICODE_STRING module_name)
{
	PPEB pPeb = PsGetProcessPeb(proc);
	if (!pPeb)
	{
		return 0;
	}
	KAPC_STATE state;
	// 将当前线程的上下文切换到目标进程上下文
	KeStackAttachProcess(proc, &state);
	PPEB_LDR_DATA pLdr = (PPEB_LDR_DATA)pPeb->Ldr;
	if (!pLdr)
	{ // 如果无法获取到加载数据结构，解除进程的堆栈附加
		KeUnstackDetachProcess(&state);
		return 0;
	}
	// 遍历加载模块列表
	for (PLIST_ENTRY list = (PLIST_ENTRY)pLdr->ModuleListLoadOrder.Flink;
		list != &pLdr->ModuleListLoadOrder;
		list = (PLIST_ENTRY)list->Flink)
	{
		PLDR_DATA_TABLE_ENTRY pEntry = CONTAINING_RECORD(list, LDR_DATA_TABLE_ENTRY, InLoadOrderModuleList);

		// 比较模块名称是否匹配
		if (RtlCompareUnicodeString(&pEntry->BaseDllName, &module_name, TRUE) == 0)
		{
			ULONG64 baseAddress = (ULONG64)pEntry->DllBase;
			// 恢复当前线程上下文
			KeUnstackDetachProcess(&state);
			// 返回虚拟基址
			return baseAddress;  
		}
	}
	KeUnstackDetachProcess(&state);
	return 0;
}
BOOLEAN write_kernel_memory(HANDLE pid, uintptr_t address, void* buffer, SIZE_T size)
{
	NTSTATUS status = STATUS_SUCCESS;
	PEPROCESS process;
	PsLookupProcessByProcessId((HANDLE)pid, &process);
	KAPC_STATE state;
	KeStackAttachProcess(process, &state);
	MEMORY_BASIC_INFORMATION info;
	status = ZwQueryVirtualMemory(ZwCurrentProcess(), (PVOID)address, MemoryBasicInformation, &info, sizeof(info), NULL);
	if (!NT_SUCCESS(status))
	{
		KeUnstackDetachProcess(&state);
		return FALSE;
	}
	if (((uintptr_t)info.BaseAddress + info.RegionSize) < (address + size))
	{
		KeUnstackDetachProcess(&state); return FALSE;
	}
	if (!(info.State & MEM_COMMIT) || (info.Protect & (PAGE_GUARD | PAGE_NOACCESS)))
	{
		KeUnstackDetachProcess(&state); return FALSE;
	}if ((info.Protect & PAGE_EXECUTE_READWRITE) || (info.Protect & PAGE_EXECUTE_WRITECOPY)
		|| (info.Protect & PAGE_READWRITE) || (info.Protect & PAGE_WRITECOPY))
	{
		RtlCopyMemory((void*)address, buffer, size);
	}
	KeUnstackDetachProcess(&state);
	return TRUE;
}
NTSTATUS writephysaddress(PVOID address, PVOID buffer, SIZE_T size, SIZE_T* written)
{
	if (!address)
		return STATUS_UNSUCCESSFUL;

	PHYSICAL_ADDRESS addr = { 0 };
	addr.QuadPart = (LONGLONG)address;

	PVOID mapped_mem = MmMapIoSpaceEx(addr, size, PAGE_READWRITE);

	if (!mapped_mem)
		return STATUS_UNSUCCESSFUL;

	memcpy(mapped_mem, buffer, size);

	*written = size;
	MmUnmapIoSpace(mapped_mem, size);
	return STATUS_SUCCESS;
}
#define WINDOWS_1803 17134
#define WINDOWS_1809 17763
#define WINDOWS_1903 18362
#define WINDOWS_1909 18363
#define WINDOWS_2004 19041
#define WINDOWS_20H2 19569
#define WINDOWS_21H2 20180
#define WINDOWS_22H2 22621
ULONG getoffsets()
{
	RTL_OSVERSIONINFOW ver = { 0 };
	RtlGetVersion(&ver);

	switch (ver.dwBuildNumber)
	{
	case WINDOWS_1803:
		return 0x0278;
		break;
	case WINDOWS_1809:
		return 0x0278;
		break;
	case WINDOWS_1903:
		return 0x0280;
		break;
	case WINDOWS_1909:
		return 0x0280;
		break;
	case WINDOWS_2004:
		return 0x0388;
		break;
	case WINDOWS_20H2:
		return 0x0388;
		break;
	case WINDOWS_21H2:
		return 0x0388;
		break;
	case WINDOWS_22H2:
		return 0x0388;
		break;
	default:
		return 0x0388;
	}
}
NTSTATUS readphysaddress(PVOID address, PVOID buffer, SIZE_T size, SIZE_T* read)
{
	if (!address)
		return STATUS_UNSUCCESSFUL;

	MM_COPY_ADDRESS addr = { 0 };
	addr.PhysicalAddress.QuadPart = (LONGLONG)address;
	return MmCopyMemory(buffer, addr, size, MM_COPY_MEMORY_PHYSICAL, read);
}
ULONG_PTR getprocessdirbase(PEPROCESS targetprocess)
{
	if (!targetprocess)
		return 0;

	PUCHAR process = (PUCHAR)targetprocess;
	ULONG_PTR process_dirbase = *(PULONG_PTR)(process + 0x28);
	if (process_dirbase == 0)
	{
		auto userdiroffset = getoffsets();
		ULONG_PTR process_userdirbase = *(PULONG_PTR)(process + userdiroffset);
		return process_userdirbase;
	}
	return process_dirbase;
}
static const ULONG64 mask = (~0xfull << 8) & 0xfffffffffull;
ULONG64 translateaddress(ULONG64 processdirbase, ULONG64 address)
{
	processdirbase &= ~0xf;

	ULONG64 pageoffset = address & ~(~0ul << 12);
	ULONG64 pte = ((address >> 12) & (0x1ffll));
	ULONG64 pt = ((address >> 21) & (0x1ffll));
	ULONG64 pd = ((address >> 30) & (0x1ffll));
	ULONG64 pdp = ((address >> 39) & (0x1ffll));

	SIZE_T readsize = 0;
	ULONG64 pdpe = 0;
	readphysaddress((void*)(processdirbase + 8 * pdp), &pdpe, sizeof(pdpe), &readsize);
	if (~pdpe & 1)
		return 0;

	ULONG64 pde = 0;
	
	readphysaddress((void*)((pdpe & mask) + 8 * pd), &pde, sizeof(pde), &readsize);
	if (~pde & 1)
		return 0;

	if (pde & 0x80)
		return (pde & (~0ull << 42 >> 12)) + (address & ~(~0ull << 30));

	ULONG64 ptraddr = 0;
	readphysaddress((void*)((pde & mask) + 8 * pt), &ptraddr, sizeof(ptraddr), &readsize);
	if (~ptraddr & 1)
		return 0;

	if (ptraddr & 0x80)
		return (ptraddr & mask) + (address & ~(~0ull << 21));

	address = 0;
	readphysaddress((void*)((ptraddr & mask) + 8 * pte), &address, sizeof(address), &readsize);
	address &= mask;

	if (!address)
		return 0;

	return address + pageoffset;
}

NTSTATUS writeprocessmemory(PEPROCESS process, PVOID address, PVOID buffer, SIZE_T size, SIZE_T* written)
{
	ULONG64 process_dirbase = getprocessdirbase(process);

	while (size)
	{
		ULONG64 addr = translateaddress(process_dirbase, (ULONG64)address + *written);
		if (!addr) return STATUS_UNSUCCESSFUL;

		ULONG64 writesize = min(PAGE_SIZE - (addr & 0xFFF), size);
		SIZE_T chunkWritten = 0;
		NTSTATUS writestatus = writephysaddress((void*)addr, (PVOID)((ULONG64)buffer + *written), writesize, &chunkWritten);
		size -= chunkWritten;
		*written += chunkWritten;
		if (writestatus != STATUS_SUCCESS) break;
		if (chunkWritten == 0) break;
	}

	return STATUS_SUCCESS;
}
NTSTATUS readprocessmemory(PEPROCESS process, PVOID address, PVOID buffer, SIZE_T size) 
{
	ULONG_PTR process_dirbase = getprocessdirbase(process);
	SIZE_T curoffset = 0;
	NTSTATUS readstatus= STATUS_SUCCESS;
	while (size)
	{
		ULONG64 addr = translateaddress(process_dirbase, (ULONG64)address + curoffset);
		if (!addr) return STATUS_UNSUCCESSFUL;

		ULONG64 readsize = min(PAGE_SIZE - (addr & 0xFFF), size);
		SIZE_T readreturn = 0;
		readstatus = readphysaddress((void*)addr, (PVOID)((ULONG64)buffer + curoffset), readsize, &readreturn);
		size -= readreturn;
		curoffset += readreturn;
		if (readstatus != STATUS_SUCCESS) break;
		if (readreturn == 0) break;
	}
	
	return readstatus;
}