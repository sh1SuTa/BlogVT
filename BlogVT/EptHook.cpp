#include"EptHOOK.h"
#include"nmd_assembly.h"
#include"Ept.h"
EptHookInfo HidePageEntry = { 0 };
PSYSTEM_SERVICE_TABLE SsdtAddr = 0;

UINT64 GetSSDT()
{
	PUCHAR msr = (PUCHAR)__readmsr(0xC0000082);
	PUCHAR startaddr = 0, Endaddr = 0;
	PUCHAR i = NULL;
	UCHAR b1, b2, b3;
	ULONG temp = 0;
	ULONGLONG addr = 0;

	if (*(msr + 0x9) == 0x00)
	{
		startaddr = msr;
		Endaddr = startaddr + 0x500;
	}
	else if (*(msr + 0x9) == 0x70)
	{
		PUCHAR pKiSystemCall64Shadow = msr;
		PUCHAR EndSearchAddress = pKiSystemCall64Shadow + 0x500;
		INT Temp = 0;
		for (i = pKiSystemCall64Shadow; i < EndSearchAddress; i++)
		{
			if (MmIsAddressValid(i) && MmIsAddressValid(i + 5))
			{
				if (*i == 0xe9 && *(i + 5) == 0xc3)
				{
					memcpy(&Temp, i + 1, 4);
					startaddr = Temp + (i + 5);
					Endaddr = startaddr + 0x500;
				}
			}
		}
	}

	for (i = startaddr; i < Endaddr; i++)
	{
		b1 = *i;
		b2 = *(i + 1);
		b3 = *(i + 2);
		if (b1 == 0x4c && b2 == 0x8d && b3 == 0x15)
		{
			memcpy(&temp, i + 3, 4);
			addr = (ULONGLONG)temp + (ULONGLONG)i + 7;
			return addr;
		}
	}
	return 0;
}

UINT64 GetSsdtFunAddr(ULONG dwIndex)
{
	if (!SsdtAddr) {
		SsdtAddr = (PSYSTEM_SERVICE_TABLE)GetSSDT();
		if (!SsdtAddr) return 0;
	}

	PULONG lpBase = (PULONG)SsdtAddr->ServiceTableBase;
	ULONG dwCount = (ULONG)SsdtAddr->NumberOfServices;
	UINT64 lpAddr = 0;
	ULONG dwOffset = lpBase[dwIndex];

	if (dwIndex >= dwCount) return NULL;

	if (dwOffset & 0x80000000)
		dwOffset = (dwOffset >> 4) | 0xF0000000;
	else
		dwOffset >>= 4;
	lpAddr = (UINT64)((PUCHAR)lpBase + (LONG)dwOffset);

	return lpAddr;
}

//获取>=12个字节的指令长度
ULONG_PTR GetWriteCodeLen(PVOID buffer)
{
	const char* const buffer_end = (char*)buffer + 45;

	nmd_x86_instruction instruction;
	char formatted_instruction[128];

	for (size_t i = 0; i < 45; i += instruction.length)
	{

		if (i >= 12) return i;
		if (!nmd_decode_x86((char*)buffer + i, buffer_end - ((char*)buffer + i), &instruction, NMD_X86_MODE_64, NMD_X86_DECODER_FLAGS_MINIMAL))
			break;
#pragma warning(push)
#pragma warning(disable:4245)
		nmd_format_x86(&instruction, formatted_instruction, NMD_X86_INVALID_RUNTIME_ADDRESS, NMD_X86_FORMAT_FLAGS_DEFAULT);
#pragma warning(pop)
	}

	return 0;
}

//通过物理地址，遍历HOOK信息链表，获取对应的HOOK信息
PEptHookInfo GetHookInfoByPA(ULONG_PTR physAddr)
{
	if (HidePageEntry.list.Flink == NULL || IsListEmpty(&HidePageEntry.list))
		return NULL;

	physAddr &= 0xFFFFFFFFFFFFF000;

	for (PLIST_ENTRY pListEntry = HidePageEntry.list.Flink; pListEntry != &HidePageEntry.list; pListEntry = pListEntry->Flink)
	{
		PEptHookInfo pEntry = CONTAINING_RECORD(pListEntry, EptHookInfo, list);
		if ((physAddr == pEntry->FakePagePhyAddr || physAddr == pEntry->RealPagePhyAddr) && physAddr)
			return pEntry;
	}
	return NULL;
}

//同上，这里是虚拟地址
PEptHookInfo GetHookInfoByFunAddr(ULONG_PTR vaAddr)
{
	if (HidePageEntry.list.Flink == NULL || IsListEmpty(&HidePageEntry.list))
		return NULL;

	for (PLIST_ENTRY pListEntry = HidePageEntry.list.Flink; pListEntry != &HidePageEntry.list; pListEntry = pListEntry->Flink)
	{
		PEptHookInfo pEntry = CONTAINING_RECORD(pListEntry, EptHookInfo, list);
		if (vaAddr == pEntry->OriginalFunAddr && vaAddr)
			return pEntry;
	}
	return NULL;
}
//返回 TRUE 表示覆盖范围涉及的所有 GVA 页面都映射到同一个 4KB 物理页
BOOLEAN IsGvaRangeInSamePhysicalPage(PVOID StartGva,SIZE_T Length
)
{
	if (StartGva == NULL || Length == 0)
		return FALSE;

	ULONG_PTR startVa = (ULONG_PTR)StartGva;
	ULONG_PTR maxVa = ~(ULONG_PTR)0;

	// 计算最后一个被覆盖的字节，注意 Length - 1
	if (Length - 1 > maxVa - startVa)
		return FALSE;

	ULONG_PTR endVa = startVa + Length - 1;

	// 获取起始地址对应的物理地址
	PHYSICAL_ADDRESS startPa =
		MmGetPhysicalAddress((PVOID)startVa);

	// 获取覆盖末尾对应的物理地址
	PHYSICAL_ADDRESS endPa =
		MmGetPhysicalAddress((PVOID)endVa);

	ULONG_PTR pageMask =
		~((ULONG_PTR)PAGE_SIZE - 1);

	// 起始物理页基址
	ULONG_PTR startPagePa =
		(ULONG_PTR)startPa.QuadPart & pageMask;

	// 末尾物理页基址
	ULONG_PTR endPagePa =
		(ULONG_PTR)endPa.QuadPart & pageMask;

	// 起始和末尾不属于同一个物理页
	if (startPagePa != endPagePa)
		return FALSE;

	// 检查中间经过的每一个 GVA 页面，
	// 避免仅比较首尾地址遗漏中间页面。
	ULONG_PTR currentVaPage = startVa & pageMask;
	ULONG_PTR lastVaPage = endVa & pageMask;

	while (currentVaPage < lastVaPage)
	{
		if (currentVaPage > maxVa - PAGE_SIZE)
			return FALSE;

		currentVaPage += PAGE_SIZE;

		PHYSICAL_ADDRESS currentPa =
			MmGetPhysicalAddress((PVOID)currentVaPage);

		ULONG_PTR currentPagePa =
			(ULONG_PTR)currentPa.QuadPart & pageMask;

		if (currentPagePa != startPagePa)
			return FALSE;
	}

	return TRUE;
}

// 大页转成 4KB PTE 时需要保留的叶子标志
#define EPT_LEAF_FLAGS_MASK         0x800000000000077FULL
PVOID EptHOOK(ULONG_PTR FunAddr, PVOID FakeFun) {
	 //已经HOOK过了就不要再HOOK了
	if (GetHookInfoByFunAddr(FunAddr)) {
		Log("函数已经HOOK过了！");
		return NULL;
	}
	//配置跳转的代码
	UCHAR JmpFakeAddr[] = "\x48\xB8\x00\x00\x00\x00\x00\x00\x00\x00\x50\xC3";//mov rax, FakeFun; push rax; ret
	memcpy(JmpFakeAddr + 2, &FakeFun, 8);
	//判断当前虚拟地址所在的页是否4KB页，如果不是4KB页，就不支持HOOK
	//TODO
	// 确保覆盖长度足够容纳 12 字节跳转
	ULONG_PTR WriteLen = GetWriteCodeLen((PVOID)FunAddr);
	if (WriteLen < 12) {
		Log("函数头部长度不足以进行HOOK");
		return NULL;
	}
	
	//获取函数所在的页的GUEST物理地址
	ULONG64 FunInPTEPagePa = MmGetPhysicalAddress((PVOID)(FunAddr & 0xFFFFFFFFFFFFF000)).QuadPart;
	//获取函数所在的PDE页物理地址
	EPT_PDE* pPDE = GetPDEByGpa_ForLargePage(FunInPTEPagePa);
	
	//分配一个PT
	PVOID PTVirtual = kmalloc(PAGE_SIZE);
	if (!PTVirtual) {
		Log("分配PT失败");
		return NULL;
	}
	ULONG64 PTPhyAddr = MmGetPhysicalAddress(PTVirtual).QuadPart;
	// 确保 4KB 对齐
	if (PTPhyAddr & 0xFFF)
	{
		Log("PT 物理地址未对齐！");
		MmFreeContiguousMemory(PTVirtual);
		return NULL;
	}
	// 5. 获取原始大页的叶子权限和属性
	ULONG64 leafFlags =pPDE->All & EPT_LEAF_FLAGS_MASK;
	// 2. 获取原始 2MB HPA 基址
	ULONG64 originalHpaBase = pPDE->Fields_2M.PageFrameNumber;
	//填充 512 个 4KB PTE
	ULONG64* pPTE = (ULONG64*)PTVirtual;
	for (ULONG_PTR PT_Index = 0; PT_Index < 512; PT_Index++)
	{
		ULONG64 hpa =
			originalHpaBase + (ULONG64)PT_Index * PAGE_SIZE;

		pPTE[PT_Index] = hpa | leafFlags;
	}
	
	//设置PDE的PageSize为0，表示它是4KB页（确保在最后做，避免恰好访问导致EPT Misconfiguration）
	pPDE->Fields_2M.PageSize = 0;


	// 7. 构造新的非叶子 PDE用于设置PDE的物理地址字段为PT的物理地址
	// 保留 R/W/X、Accessed、User Execute
	// 其他不属于 PT 指针格式的字段清零
	ULONG64 parentFlags =
		pPDE->All & (0x7ULL | (1ULL << 8) | (1ULL << 10));

	ULONG64 newPde =PTPhyAddr  | parentFlags;

	// 8. 原子替换 PDE
	InterlockedExchange64(
		(volatile LONG64*)pPDE,
		(LONG64)newPde
	);
	//复制原函数页面
	ULONG_PTR fakePage = (ULONG_PTR)kmalloc(PAGE_SIZE);
	RtlCopyMemory((PVOID)fakePage, (PVOID)(FunAddr & 0xFFFFFFFFFFFFF000), PAGE_SIZE);

	//原函数被覆盖的代码+跳回原函数
	PVOID OriginalFunHeadCode = 0;
	OriginalFunHeadCode = kmalloc(WriteLen + 14);
	RtlFillMemory(OriginalFunHeadCode, WriteLen + 14, 0x90);
	memcpy(OriginalFunHeadCode, (PVOID)FunAddr, WriteLen);
	UCHAR JmpOriginalFun[] = "\xFF\x25\x00\x00\x00\x00\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF";//jmp qword ptr [rip+0]
	memcpy((PCHAR)(OriginalFunHeadCode)+WriteLen, JmpOriginalFun, 14);
	//假页面塞上跳转到代理函数的代码
	ULONG_PTR offset = FunAddr - (FunAddr & 0xFFFFFFFFFFFFF000);
	RtlFillMemory((PVOID)(fakePage + offset), WriteLen, 0x90);
	//TODO 如果此时FunAddr在4K边界,memcpy 可能越界
	memcpy((PVOID)(fakePage + offset), &JmpFakeAddr, 12);
	//初始化链表
	if (HidePageEntry.list.Flink == NULL) {
		InitializeListHead(&HidePageEntry.list);
	}
	//填写HOOK信息
	PEptHookInfo hidePage = (PEptHookInfo)kmalloc(sizeof(EptHookInfo));
	hidePage->FakePageVaAddr = fakePage;
	hidePage->FakePagePhyAddr = MmGetPhysicalAddress((PVOID)fakePage).QuadPart & 0xFFFFFFFFFFFFF000;//TODO需要判断Guest的页表是否是4K页
	hidePage->RealPagePhyAddr = FunInPTEPagePa;
	hidePage->OriginalFunAddr = FunAddr;
	hidePage->OriginalFunHeadCode = (ULONG_PTR)OriginalFunHeadCode;

	//插入链表
	InsertTailList(&HidePageEntry.list, &hidePage->list);

	//VmCall，进入HOST操作EPT
	AsmVmxCall(CallEptHook, (ULONG_PTR)hidePage);
	return OriginalFunHeadCode;
}
BOOLEAN EptHOOK_NoJumpOriginal(ULONG_PTR FunAddr, PVOID FakeFun) {
	if (GetHookInfoByFunAddr(FunAddr)) {
		Log("函数已经HOOK过了！");
		return NULL;
	}
	UCHAR JmpFakeAddr[] = {0x48,0xB8,00,00,00,00,00,00,00,00,0x50,0xC3};//mov rax, FakeFun; push rax; ret
	memcpy(JmpFakeAddr + 2, &FakeFun, 8);
	//获取函数所在的页的GUEST物理地址,TODO 注意 页不在物理内存（被换页换出）时返回 0,可考虑使用IoAllocateMdl锁定页
	ULONG64 FunInPTEPagePa = MmGetPhysicalAddress((PVOID)(FunAddr & 0xFFFFFFFFFFFFF000)).QuadPart;
	if (FunInPTEPagePa == 0) {
		LogErr("函数所在的页不在物理内存中！");
		return NULL;
	}
	//Guest 页 ->HOST PDE 页物理地址
	EPT_PDE* pPDE = GetPDEByGpa_ForLargePage(FunInPTEPagePa);
	//分配一个PT
	PVOID PTVirtual = kmalloc(PAGE_SIZE);
	if (!PTVirtual) {
		Log("分配PT失败");
		return NULL;
	}
	ULONG64 PTPhyAddr = MmGetPhysicalAddress(PTVirtual).QuadPart;
	//获取原始PD大页的叶子权限和属性
	ULONG64 leafFlags = pPDE->All & EPT_LEAF_FLAGS_MASK;
	//PTE的物理地址是12-51或12-47，originalHpaBase放在21-47，也就是说完整的64位PTE中12-23位是0
	ULONG64 originalHpaBase = (ULONG64)pPDE->Fields_2M.PageFrameNumber << 21;
	//填充 512 个 4KB PTE
	ULONG64* pPT = (ULONG64*)PTVirtual;
	for (ULONG_PTR PT_Index = 0; PT_Index < 512; PT_Index++)
	{
		ULONG64 hpa =originalHpaBase + (ULONG64)PT_Index * PAGE_SIZE;

		pPT[PT_Index] = hpa | leafFlags;
	}

	


	//  构造新的非叶子 PDE用于设置PDE的物理地址字段为PT的物理地址
	// 保留 R/W/X、Accessed、User Execute
	// 其他不属于 PT 指针格式的字段清零
	ULONG64 parentFlags =	pPDE->All & (0x7ULL | (1ULL << 8) | (1ULL << 10));
	
	ULONG64 newPde = PTPhyAddr | parentFlags;

	// 原子替换 PDE，此后PDE指向PT，原来的大页被覆盖
	InterlockedExchange64(
		(volatile LONG64*)pPDE,
		(LONG64)newPde
	);
	
	//复制原函数页面
	ULONG_PTR fakePage = (ULONG_PTR)kmalloc(PAGE_SIZE);
	RtlCopyMemory((PVOID)fakePage, (PVOID)(FunAddr & 0xFFFFFFFFFFFFF000), PAGE_SIZE);
	//计算函数在页内的偏移量
	ULONG_PTR offset = FunAddr - (FunAddr & 0xFFFFFFFFFFFFF000);
	memcpy((PVOID)(fakePage + offset), &JmpFakeAddr, 12);
	//初始化链表
	if (HidePageEntry.list.Flink == NULL) {
		InitializeListHead(&HidePageEntry.list);
	}
	//填写HOOK信息
	PEptHookInfo hidePage = (PEptHookInfo)kmalloc(sizeof(EptHookInfo));
	//很显然，假页的地址是我们分配的fakePage，和原来不是恒等映射了
	hidePage->FakePageVaAddr = fakePage;
	//TODO需要判断Guest的页表是否是4K页
	hidePage->FakePagePhyAddr = MmGetPhysicalAddress((PVOID)fakePage).QuadPart & 0xFFFFFFFFFFFFF000;
	hidePage->RealPagePhyAddr = FunInPTEPagePa;
	hidePage->OriginalFunAddr = FunAddr;
	hidePage->OriginalFunHeadCode = NULL;
	hidePage->PT_Virtual = (ULONG_PTR)PTVirtual;

	//插入链表
	InsertTailList(&HidePageEntry.list, &hidePage->list);

	//VmCall，进入HOST操作EPT
	AsmVmxCall(CallEptHook, (ULONG_PTR)hidePage);
	return TRUE;
}
PVOID EptHOOK_Only4K(ULONG_PTR FunAddr, PVOID FakeFun)
{

	PVOID OriginalFunHeadCode = 0;


	/*
	跳到代理函数千万不能用jmp qword ptr [***]的方式，
	这样会读取该指令之后的地址(该指令之后的地址存储代理函数地址)
	导致不停触发EptViolation
	*/
	UCHAR JmpFakeAddr[] = "\x48\xB8\x00\x00\x00\x00\x00\x00\x00\x00\x50\xC3";//mov rax, FakeFun; push rax; ret
	UCHAR JmpOriginalFun[] = "\xFF\x25\x00\x00\x00\x00\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF";//jmp qword ptr [rip+0]

	if (GetHookInfoByFunAddr(FunAddr)) return NULL;

	/*
	配置跳转的代码
	*/
	memcpy(JmpFakeAddr + 2, &FakeFun, 8);

	
	ULONG_PTR WriteLen = GetWriteCodeLen((PVOID)FunAddr);//被覆盖的长度
	// 确保覆盖长度足够容纳 12 字节跳转
	if (WriteLen < 12) {
		Log("函数头部长度不足以进行HOOK");
		return NULL;
	}
	ULONG_PTR JmpOriginalAddr = FunAddr + WriteLen;//要跳回去的虚拟地址
	memcpy(JmpOriginalFun + 6, &JmpOriginalAddr, 8);

	//复制原函数页面
	ULONG_PTR fakePage = (ULONG_PTR)kmalloc(PAGE_SIZE);
	RtlCopyMemory((PVOID)fakePage, (PVOID)(FunAddr & 0xFFFFFFFFFFFFF000), PAGE_SIZE);

	//保存原函数被修改的代码和跳回原函数
	OriginalFunHeadCode = kmalloc(WriteLen + 14);
	RtlFillMemory(OriginalFunHeadCode, WriteLen + 14, 0x90);
	memcpy(OriginalFunHeadCode, (PVOID)FunAddr, WriteLen);
	memcpy((PCHAR)(OriginalFunHeadCode)+WriteLen, JmpOriginalFun, 14);

	//假页面塞上跳转到代理函数的代码
	ULONG_PTR offset = FunAddr - (FunAddr & 0xFFFFFFFFFFFFF000);
	RtlFillMemory((PVOID)(fakePage + offset), WriteLen, 0x90);
	memcpy((PVOID)(fakePage + offset), &JmpFakeAddr, 12);//如果此时FunAddr在4K边界,memcpy 可能越界

	//初始化链表
	if (HidePageEntry.list.Flink == NULL) {
		InitializeListHead(&HidePageEntry.list);
	}

	//填写HOOK信息
	PEptHookInfo hidePage = (PEptHookInfo)kmalloc(sizeof(EptHookInfo));
	hidePage->FakePageVaAddr = fakePage;
	hidePage->FakePagePhyAddr = MmGetPhysicalAddress((PVOID)fakePage).QuadPart & 0xFFFFFFFFFFFFF000;
	hidePage->RealPagePhyAddr = MmGetPhysicalAddress((PVOID)(FunAddr & 0xFFFFFFFFFFFFF000)).QuadPart;
	hidePage->OriginalFunAddr = FunAddr;
	hidePage->OriginalFunHeadCode = (ULONG_PTR)OriginalFunHeadCode;

	//插入链表
	InsertTailList(&HidePageEntry.list, &hidePage->list);

	//VmCall，进入HOST操作EPT
	AsmVmxCall(CallEptHook, (ULONG_PTR)hidePage);
	return OriginalFunHeadCode;
}

VOID EptUnHOOK(ULONG_PTR FunAddr)
{
	PEptHookInfo hookInfo = GetHookInfoByFunAddr(FunAddr);
	if (!hookInfo) return;

	AsmVmxCall(CallEptUnHook, (ULONG_PTR)hookInfo);

	kfree((PVOID)hookInfo->OriginalFunHeadCode);
	kfree((PVOID)hookInfo->FakePageVaAddr);
}

//销毁所有HOOK
VOID DestroyEptHook()
{
	if (HidePageEntry.list.Flink == NULL || IsListEmpty(&HidePageEntry.list))
		return;

	for (PLIST_ENTRY pListEntry = HidePageEntry.list.Flink; pListEntry != &HidePageEntry.list; pListEntry = pListEntry->Flink)
	{
		PEptHookInfo pEntry = CONTAINING_RECORD(pListEntry, EptHookInfo, list);
		EptUnHOOK(pEntry->OriginalFunAddr);
	}
}