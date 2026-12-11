#include"TinyVT.h"
#include"EPT.h"
#include"util.h"
//一共要管理多大的内存
#define TOTAL_MEM 32

//指向整个EPT的指针
Eptp EptP = { 0 };
//分配的总内存的首地址
PCHAR EptMem = 0;
//有时候EPT并不是必须的，这里是是否启用EPT
BOOLEAN UseEpt = TRUE;

//通过物理地址获取对应的PTE，仅适用于9 9 9 9 12 分页
EptCommonEntry* GetPteByPhyAddr(ULONG_PTR addr)
{
	//根据9 9 9 9 12 分页获取各个表的下标
	//1 张 PML4T，1 张 PDPT，32 张 PDT，16384 张 PT
	ULONG_PTR PDPT_Index = (addr >> (9 + 9 + 12)) & 0x1FF;
	ULONG_PTR PDT_Index = (addr >> (9 + 12)) & 0x1FF;
	ULONG_PTR PT_Index = (addr >> 12) & 0x1FF;

	//求得每一等分，每一等分是一个PDT+512个PT，排除后两页
	//PDPT_Index得到哪张是PDT，第一页是PDT，不要
	//{ [PDT + 512个PT] , [PDT + 512个PT], [PDT + 512个PT]... ...共32个，PML4T，PDPT }
	ULONG_PTR offset =513 * PDPT_Index	+ 1+ PDT_Index;

	ULONG_PTR* PTE = (ULONG_PTR*)(EptMem + offset * PAGE_SIZE) + PT_Index;
	return (EptCommonEntry*)PTE;
}
#define PAGE_SIZE_2MB (1ULL << 21)
#define EPT_R         (1ULL << 0)
#define EPT_W         (1ULL << 1)
#define EPT_X         (1ULL << 2)
#define EPT_UC        (0ULL << 3)  // 0x00，UC
#define EPT_WB        (6ULL << 3)
#define EPT_LARGE     (1ULL << 7)

#define EPT_RWX (EPT_R | EPT_W | EPT_X)
BOOLEAN InitLargePages()
{
	PPHYSICAL_MEMORY_RANGE memRange = MmGetPhysicalMemoryRanges();
	EptMem = (PCHAR)kmalloc((2 + 512) * PAGE_SIZE);
	if (!EptMem) return FALSE;
	ULONG_PTR* pml4 = (ULONG_PTR*)(EptMem + 512 * PAGE_SIZE);
	ULONG_PTR* pdpt = (ULONG_PTR*)(EptMem + 513 * PAGE_SIZE);
	pml4[0] = MmGetPhysicalAddress(pdpt).QuadPart | EPT_RWX;


	//1 张 PML4T，1 张 PDPT，512 张 大页PDT
	for (ULONG64 i = 0; i < 512; i++)
	{
		ULONG_PTR* PD = (ULONG_PTR*)(EptMem + PAGE_SIZE * i);
		pdpt[i] = MmGetPhysicalAddress(PD).QuadPart | EPT_RWX;
		for (size_t PD_index = 0; PD_index < 512; PD_index++)
		{
			ULONG64 PDE = ((i * 512) + PD_index) * 2 * 1024 * 1024;//2MB=2*1024*1024
			BOOLEAN isRam = IsPhysicalRangeInRam(
				memRange,PDE,
				2 * 1024 * 1024
			);
			if (isRam) {
				PD[PD_index] =	PDE |
					EPT_RWX |
					EPT_WB |
					EPT_LARGE;
			}
			else
			{
				PD[PD_index] =
					PDE |
					EPT_RWX |
					EPT_UC |
					EPT_LARGE;
			}
			
		}
	}

	ExFreePool(memRange);
	EptP.all = MmGetPhysicalAddress(pml4).QuadPart + 7;
	//填0或6
	ULONGLONG memory_type = __readmsr(MsrVmxEptVpidCap);
	Log("EPT memory_type=0x%llX", memory_type);
	if (memory_type & (1ULL << 14))        // 支持 WB
		EptP.fields.memory_type = 6;   // WB
	else if (memory_type & (1ULL << 8))    // 只支持 UC
		EptP.fields.memory_type = 0;   // UC
	else {
		Log("CPU 既不支持 WB 也不支持 UC 的 EPT memory type");
		return FALSE;
	}

	//使用的页表的级数-1，这里是9 9 9 9 12 分页共4级
	EptP.fields.page_walk_length = 3;
	return TRUE;
}
EPT_PDE* GetPDEByGpa_ForLargePage(ULONG_PTR addr)
{
	// Implementation for getting PDE by guest physical address
	ULONG_PTR PDPT_Index = (addr >> 30) & 0x1FF;
	ULONG_PTR PD_Index = (addr >> (9 + 12)) & 0x1FF;
	//剩下21位0:20是页内偏移
	// 每个 PDPT 项对应一个 PDT

	ULONG_PTR* PDT =
		(ULONG_PTR*)(EptMem + PDPT_Index * PAGE_SIZE);

	return (EPT_PDE*)&PDT[PD_Index];

}
BOOLEAN InitEpt()
{
	if (!UseEpt) {
		Log("未使用EPT");
		return TRUE;
	}
	ULONG_PTR index = 0;
	ULONG_PTR* PML4T = 0, * PDPT = 0;

	//分配总的内存，其中2代表PML4T和PDPT需要的两页内存，TOTAL_MEM是PDT，TOTAL_MEM * 512是PT
	EptMem = (PCHAR)kmalloc((2 + TOTAL_MEM + TOTAL_MEM * 512) * PAGE_SIZE);
	if (!EptMem) return FALSE;

	//最后两页给PML4T和PDPT，这里类似一个每项大小为4KB的数组，第一项为(EptMem + 0 * PAGE_SIZE)
	//1 张 PML4T，1 张 PDPT，32 张 PDT，16384 张 PT
	PML4T = (ULONG_PTR*)(EptMem + (TOTAL_MEM + TOTAL_MEM * 512) * PAGE_SIZE);
	PDPT = (ULONG_PTR*)(EptMem + (1 + TOTAL_MEM + TOTAL_MEM * 512) * PAGE_SIZE);

	/*
	总的内存布局就是就是
	EptMem = {[PDT+512个PT],[PDT+512个PT],[PDT+512个PT]...共32个[PDT+512个PT]，PML4T，PDPT}
	*/

	//加7表示可读可写可执行权限
	PML4T[0] = MmGetPhysicalAddress(PDPT).QuadPart + 7;
	for (ULONG_PTR PDPT_Index = 0; PDPT_Index < TOTAL_MEM; PDPT_Index++)
	{
		//分配一页给PDT
		ULONG_PTR* PDT = (ULONG_PTR*)(EptMem + PAGE_SIZE * index++);
		//初始化PDPTE
		PDPT[PDPT_Index] = MmGetPhysicalAddress(PDT).QuadPart + 7;

		for (ULONG_PTR PDT_Index = 0; PDT_Index < 512; PDT_Index++)
		{
			//分配一页给PT
			ULONG_PTR* PT = (ULONG_PTR*)(EptMem + PAGE_SIZE * index++);
			//初始化PDE
			PDT[PDT_Index] = MmGetPhysicalAddress(PT).QuadPart + 7;

			for (ULONG_PTR PT_Index = 0; PT_Index < 512; PT_Index++)
			{
				//初始化PTE
				PT[PT_Index] = (PDPT_Index * (1 << 30) + PDT_Index * (1 << 21) + PT_Index * (1 << 12) + 0x37);
			}
		}
	}

	//IA32手册24.6.11
	EptP.all = MmGetPhysicalAddress(PML4T).QuadPart + 7;

	//填0或6
	ULONGLONG memory_type = __readmsr(MsrVmxEptVpidCap);
	//跟二进制的100000000做与运算，看看第8位是否为1,为1可以填0，否则填6
	memory_type &= 0x100;
	EptP.fields.memory_type = memory_type ? 0:6;

	//使用的页表的级数-1，这里是9 9 9 9 12 分页共4级
	EptP.fields.page_walk_length = 3;

	return TRUE;
}