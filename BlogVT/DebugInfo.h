#pragma once
#include<ntddk.h>
struct INIT_SNAPSHOT
{
    ULONG Cpu;
    volatile LONG Valid;

    ULONG64 ApicBase;

    ULONG64 GuestRip;
    ULONG64 GuestRsp;
    ULONG64 GuestCr3;
    ULONG64 GuestCr0;
    ULONG64 GuestCr4;
    ULONG64 GuestRflags;

    ULONG64 HostCr3;

    ULONG64 ExitReason;
    ULONG64 ExitQualification;

    ULONG VmreadFailureMask;
};

