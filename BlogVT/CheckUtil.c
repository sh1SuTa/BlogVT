
#pragma once
#include"CheckUtil.h"

BOOLEAN checkWait_for_SIPI()
{
    ULONG64 vmxMisc = __readmsr(MsrVmxMisc);

    BOOLEAN supportWaitSipi =
        (vmxMisc & (1ULL << 8)) != 0;
    return supportWaitSipi;
}
BOOLEAN checkIsBsp(ULONG index) {
    ULONG64 apicBase = __readmsr(MsrApicBase);
    DbgPrintEx(0, 0, "[+] CPU%u APIC_BASE=%llX, isBsp=%llu", index, apicBase,
        (apicBase >> 8) & 1);
    return TRUE;
}
BOOLEAN supIsLA57Enabled()
{
    // CR4.LA57 ÊÇµÚ 12 Î» (1 << 12 == 0x1000)
    return (__readcr4() & 0x1000) != 0;
}