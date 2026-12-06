#pragma once
#include<ntddk.h>
 //1 = 2M 大页, 0 = 4K 小页 
#define EPT_USE_LARGE_PAGE   1
typedef union _EPT_PDE_2MB
{
    ULONG64 All;

    struct
    {
        ULONG64 Read : 1;             // 0
        ULONG64 Write : 1;            // 1
        ULONG64 Execute : 1;          // 2

        ULONG64 MemoryType : 3;       // 3~5
        ULONG64 IgnorePAT : 1;        // 6
        ULONG64 PageSize : 1;         // 7 当前 PDE 直接映射 2MB 页面

        ULONG64 Accessed : 1;         // 8
        ULONG64 Dirty : 1;            // 9
        ULONG64 UserExecute : 1;      // 10
        ULONG64 Ignored1 : 1;         // 11

        ULONG64 Reserved : 9;         // 12~20
        ULONG64 PageFrameNumber : 31; // 21~51 2MB 物理页基址

        ULONG64 Reserved2 : 11;       // 52~62
        ULONG64 SuppressVE : 1;       // 63
    } Fields;
    struct
    {
        ULONG64 Read : 1;             // 0
        ULONG64 Write : 1;            // 1
        ULONG64 Execute : 1;          // 2

        ULONG64 Reserved0 : 4;       // 3~6 必须为 0
        ULONG64 PageSize : 1;         // 7 当前 PDE 映射 PT ,必须为 0

        ULONG64 Accessed : 1;         // 8
        ULONG64 Ignored : 1;            // 9
        ULONG64 UserExecute : 1;      // 10 User Execute（MBEC 启用时）
        ULONG64 Ignored1 : 1;         // 11

        ULONG64 PTPhysical : 40; // 12~51 PT 物理页基址

        ULONG64 Reserved2 : 11;       // 52~62
        ULONG64 SuppressVE : 1;       // 63
    } PDE;


} EPT_PDE_2MB, * PEPT_PDE_2MB;
EXTERN_C BOOLEAN InitLargePages();
EPT_PDE_2MB* GetPDEByGpa_ForLargePage(ULONG_PTR addr);