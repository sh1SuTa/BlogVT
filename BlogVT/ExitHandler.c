#include"ExitHandler.h"
#include"def.h"
VCPU g_vcpu[16] = { 
    {0,0,0,0,0,0xFFFF0FF0},
    {0,0,0,0,0,0xFFFF0FF0}
};
void VmxRestoreHostCr2()
{
    ULONG index = KeGetCurrentProcessorNumberEx(NULL);

    NT_ASSERT(index < RTL_NUMBER_OF(g_vcpu));

    __writecr2(g_vcpu[index].HostCR2);
}
void VmxSaveHostCr2()
{
    ULONG index = KeGetCurrentProcessorNumberEx(NULL);

    NT_ASSERT(index < RTL_NUMBER_OF(g_vcpu));

    g_vcpu[index].HostCR2 = __readcr2();
}
void VmxInitGuestStateAfterExitInit(GpRegisters* guestRegs, ULONG currentCPU
) {
	(currentCPU);
	

	__vmx_vmwrite(GuestRflags, 0x2);
	__vmx_vmwrite(GuestRip, 0xFFF0);
	size_t oldCr0;
	__vmx_vmread(GuestCr0, &oldCr0);
	ULONG64 initCr0 =
		(oldCr0 & (CR0_CD | CR0_NW))
		| CR0_ET
		| CR0_NE;
	__vmx_vmwrite(GuestCr0, initCr0);
	guestRegs->Cr2 = 0;
	__vmx_vmwrite(GuestCr3, 0);
	//设置CR4
	//size_t CR4;
	//__vmx_vmread(GuestCr4, &CR4);
	ULONG64 cr4Fixed0 = __readmsr(0x488);
	ULONG64 cr4Fixed1 = __readmsr(0x489);
	__vmx_vmwrite(GuestCr4, cr4Fixed0 & cr4Fixed1);//(GuestCr4 | cr4Fixed0) & cr4Fixed1完整公式，AP时此次CR4认为0
	//设置Cr4GuestHostMask
#define CR4_VMXE (1ULL << 13)
	ULONG64 cr4Mask = 0;
	__vmx_vmread(Cr4GuestHostMask, &cr4Mask);
	cr4Mask |= CR4_VMXE;
	__vmx_vmwrite(Cr4GuestHostMask, cr4Mask);
	//设置Cr4ReadShadow
	ULONG64 shadow = 0;
	__vmx_vmread(Cr4ReadShadow, &shadow);
	shadow &= ~CR4_VMXE;
	__vmx_vmwrite(Cr4ReadShadow, shadow);
	__vmx_vmwrite(GuestCsSelector, 0xF000);
	__vmx_vmwrite(GuestCsBase, 0xFFFF0000);
	__vmx_vmwrite(GuestCsLimit, 0xFFFF);
	__vmx_vmwrite(GuestCsAccessRight, 0x9B);
	__vmx_vmwrite(GuestSsSelector, 0);
	__vmx_vmwrite(GuestSsBase, 0);
	__vmx_vmwrite(GuestSsLimit, 0xFFFF);
	__vmx_vmwrite(GuestSsAccessRight, 0x93);
	__vmx_vmwrite(GuestDsSelector, 0);
	__vmx_vmwrite(GuestDsBase, 0);
	__vmx_vmwrite(GuestDsLimit, 0xFFFF);
	__vmx_vmwrite(GuestDsAccessRight, 0x93);
	__vmx_vmwrite(GuestEsSelector, 0);
	__vmx_vmwrite(GuestEsBase, 0);
	__vmx_vmwrite(GuestEsLimit, 0xFFFF);
	__vmx_vmwrite(GuestEsAccessRight, 0x93);
	__vmx_vmwrite(GuestFsSelector, 0);
	__vmx_vmwrite(GuestFsBase, 0);
	__vmx_vmwrite(GuestFsLimit, 0xFFFF);
	__vmx_vmwrite(GuestFsAccessRight, 0x93);
	__vmx_vmwrite(GuestGsSelector, 0);
	__vmx_vmwrite(GuestGsBase, 0);
	__vmx_vmwrite(GuestGsLimit, 0xFFFF);
	__vmx_vmwrite(GuestGsAccessRight, 0x93);
	//不需要通过段描述符的 Access Rights 来描述自身属性
	__vmx_vmwrite(GuestGDTRBase, 0);
	__vmx_vmwrite(GuestGDTRLimit, 0xFFFF);
	__vmx_vmwrite(GuestIDTRBase, 0);
	__vmx_vmwrite(GuestIDTRLimit, 0xFFFF);

	__vmx_vmwrite(GuestLDTRSelector, 0);
	__vmx_vmwrite(GuestLDTRLimit, 0xFFFF);
	__vmx_vmwrite(GuestLDTRBase, 0);
	__vmx_vmwrite(GuestLDTRAccessRight, 0x82);
	__vmx_vmwrite(GuestTRSelector, 0);
	__vmx_vmwrite(GuestTRBase, 0);
	__vmx_vmwrite(GuestTRLimit, 0xFFFF);
	__vmx_vmwrite(GuestTRAccessRight, 0x83);

	__vmx_vmwrite(GuestIa32BndCfgs, 0);
	__vmx_vmwrite(GuestIa32EferCtl, 0);
	ULONG64 entryControls = 0;
	__vmx_vmread(VmEntryControls, &entryControls);
	entryControls &= ~(1u << 9); // IA-32e mode guest = 0
	__vmx_vmwrite(VmEntryControls, entryControls);

	guestRegs->ax = 0x0;
	guestRegs->bx = 0;
	guestRegs->cx = 0;
	int cpuInfo[4] = {0};
	__cpuid(cpuInfo, 1);// CPUID.01H:EAX
	ULONG32 processorSignature = (ULONG32)cpuInfo[0];
	guestRegs->dx = processorSignature;
	__vmx_vmwrite(GuestRsp, 0);
	guestRegs->bp = 0;
	guestRegs->si = 0;
	guestRegs->di = 0;
	guestRegs->r8 = 0;
	guestRegs->r9 = 0;
	guestRegs->r10 = 0;
	guestRegs->r11 = 0;
	guestRegs->r12 = 0;
	guestRegs->r13 = 0;
	guestRegs->r14 = 0;
	guestRegs->r15 = 0;

	guestRegs->DR0 = 0;
	guestRegs->DR1 = 0;
	guestRegs->DR2 = 0;
	guestRegs->DR3 = 0;
	guestRegs->DR6 = 0xFFFF0FF0;
	__vmx_vmwrite(GuestDr7, 0x400);
	__vmx_vmwrite(GuestInterruptibilityState, 0);
	//需CPU 支持 Unrestricted Guest，而且允许将 Secondary Controls 的 Bit 7 设置为 1
	SIZE_T secondaryControls = 0;
	__vmx_vmread(SecondaryProcessorBasedVmExecutionControls, &secondaryControls);
	secondaryControls |= (1ULL << 7);
	__vmx_vmwrite(SecondaryProcessorBasedVmExecutionControls, secondaryControls);
}
void ExitExceptionOrNmi_Handle(ULONG_PTR Rip) {
	VmExitInterruptionInformationField exception = { 0 };
	__vmx_vmread(VmExitInterruptionInformation, (SIZE_T*)&exception);
	SIZE_T rawInfo = 0;
	unsigned char infoStatus =__vmx_vmread(VmExitInterruptionInformation, &rawInfo);
	if (infoStatus != 0)
	{
		SIZE_T vmInstructionError = 0;

		if (infoStatus == 1)
		{
			__vmx_vmread(0x4400, &vmInstructionError);
		}

		KeBugCheckEx(0x7700B, Rip, infoStatus, vmInstructionError, 0);
		return;
	}
	ULONG32 info = (ULONG32)rawInfo;
	ULONG valid = (info >> 31) & 1;
	// Exit Reason 为 Exception or NMI 时，Valid 应当为 1
	if (!valid)
	{
		DbgPrintEx(DPFLTR_DEFAULT_ID, DPFLTR_ERROR_LEVEL, "Invalid VM_EXIT_INTERRUPTION_INFO");
		KeBugCheckEx(0x7700A, Rip, 0, rawInfo, infoStatus);
	}
	// VM-exit 和 VM-entry 的 bit 12 定义不同
	// 只保留 Vector、Interruption Type、Error Code Valid 和 Valid
	ULONG32 entryInfo = (ULONG32)exception.all & 0x80000FFF;
	switch (exception.fields.interruption_type)
	{
	case kNonMaskableInterrupt:
	{
		DbgPrintEx(DPFLTR_DEFAULT_ID, DPFLTR_ERROR_LEVEL, "Reinject NMI");

		__vmx_vmwrite(
			VmEntryInterruptionInformation,
			entryInfo
		);

		break;
	}
	case kHardwareException:
	{
		DbgPrintEx(DPFLTR_DEFAULT_ID, DPFLTR_ERROR_LEVEL, "Reinject Hardware Exception");
		// 如果异常携带错误码，需要一并注入
		if (exception.fields.error_code_valid)
		{
			SIZE_T errorCode = 0;

			__vmx_vmread(	VmExitInterruptionErrorCode,
				&errorCode
			);

			__vmx_vmwrite(VmEntryExceptionErrorCode,
				errorCode
			);
		}

		__vmx_vmwrite(
			VmEntryInterruptionInformation,
			entryInfo
		);
		break;
	}
	case kPrivilegedSoftwareException: {
		DbgPrintEx(DPFLTR_DEFAULT_ID, DPFLTR_ERROR_LEVEL, "Reinject Privileged Software Exception");
		break;
	}
	case kSoftwareException: {
		Log("Reinject Software Exception");

		SIZE_T exitInstructionLength = 0;

		__vmx_vmread(
			VmExitInstructionLength,
			&exitInstructionLength

		);
		__vmx_vmwrite(
			VmEntryInstructionLength,
			exitInstructionLength
		);
		__vmx_vmwrite(
			VmEntryInterruptionInformation,
			entryInfo
		);
	}
	default:
	{
		Log("Unknown Exception Type");
		break;
	}
	}
	
}