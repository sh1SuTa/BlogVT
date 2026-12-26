#include"def.h"
#include"util.h"
BOOLEAN CheckVTSupport()
{
	int ctx[4] = { 0 };

	//获取CPU信息，如果成功,ctx中分别会存放eax到edx的信息
	__cpuidex(ctx, 1, 0);

	//检查ecx的第五位是否为0,0表示该CPU不支持VT,IA32手册卷3C 23.6
	if ((ctx[2] & (1 << 5)) == 0)
	{
		//不支持虚拟化
		return FALSE;
	}

	return TRUE;
}

BOOLEAN CheckVTEnable()
{
	ULONG_PTR msr;
	msr = __readmsr(0x3A);

	//检查第0位是否为0,也就是BIOS中VT是否开启,0是关闭(见IA32手册卷3C 23.7,因为Windows系统本身就是在保护模式下,所以不需要检查CR0了)
	if ((msr & 1) == 0)
		return FALSE;

	return TRUE;
}

_IRQL_requires_max_(DISPATCH_LEVEL)
void* __cdecl operator new(size_t size) {
	if (size == 0) {
		size = 1;
	}
	PVOID ptr = ExAllocatePool2(POOL_FLAG_NON_PAGED, size, 'vt');
	if (ptr == NULL) {
		LogErr("new操作分配内存失败！");
	}
	return ptr;
}

_IRQL_requires_max_(DISPATCH_LEVEL)
void __cdecl operator delete(void* p, SIZE_T size) {
	UNREFERENCED_PARAMETER(size);
	if (p) {
		ExFreePoolWithTag(p, 'vt');
	}
}
//地址的低12位（bit 0~11）必然为0，非分页
PVOID kmalloc(ULONG_PTR size)
{
	PHYSICAL_ADDRESS MaxAddr = { 0 };
	MaxAddr.QuadPart = -1;
	PVOID addr = MmAllocateContiguousMemory(size, MaxAddr);
	if (addr)
		RtlSecureZeroMemory(addr, size);
	else
		Log("分配内存失败");
	return addr;
}

void kfree(PVOID p)
{
	if (p) MmFreeContiguousMemory((PVOID)p);
}
BOOLEAN IsPhysicalAddressInRam(PPHYSICAL_MEMORY_RANGE memRanges, ULONG64 PhysicalAddress)
{

	if (!memRanges)
		return FALSE;

	BOOLEAN isRam = FALSE;

	for (ULONG i = 0; ; i++)
	{
		ULONG64 start = memRanges[i].BaseAddress.QuadPart;
		ULONG64 size = memRanges[i].NumberOfBytes.QuadPart;

		// 数组结束
		if (start == 0 && size == 0)
			break;

		ULONG64 end = start + size;

		if (PhysicalAddress >= start && PhysicalAddress < end)
		{
			isRam = TRUE;
			break;
		}
	}


	return isRam;
}
BOOLEAN IsPhysicalRangeInRam(PPHYSICAL_MEMORY_RANGE memRanges,
	ULONG64 PhysicalAddress,
	SIZE_T Size
)
{
	if (Size == 0 || PhysicalAddress > MAXULONG64 - Size)
		return FALSE;


	if (!memRanges)
		return FALSE;

	BOOLEAN isRam = FALSE;

	ULONG64 rangeEnd = PhysicalAddress + Size;

	for (ULONG i = 0; ; i++)
	{
		ULONG64 start = memRanges[i].BaseAddress.QuadPart;
		ULONG64 length = memRanges[i].NumberOfBytes.QuadPart;

		if (start == 0 && length == 0)// 数组结束
			break;

		if (start > MAXULONG64 - length)
			continue;

		ULONG64 end = start + length;

		// 判断整个目标区域是否处于 RAM 范围内
		if (PhysicalAddress >= start && rangeEnd <= end)
		{
			isRam = TRUE;
			break;
		}
	}


	return isRam;
}
BOOLEAN isHaveHypervisor() {
	int cpuInfo[4];
	__cpuid(cpuInfo, 1);
	if (cpuInfo[2] & (1 << 31)) {

		LogErr("已有 Hypervisor 在运行");
		__cpuidex(cpuInfo, 0x40000000, 0);
		char out[13];
		RtlCopyMemory(out + 0, &cpuInfo[1], 4);
		RtlCopyMemory(out + 4, &cpuInfo[2], 4);
		RtlCopyMemory(out + 8, &cpuInfo[3], 4);
		out[12] = '\0';
		Log("Hypervisor vendor: %s\n", out);
		return TRUE;
	}
	return FALSE;
}