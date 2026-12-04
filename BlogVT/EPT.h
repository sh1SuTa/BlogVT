#pragma once
#include<ntddk.h>
 //1 = 2M 大页, 0 = 4K 小页 
#define EPT_USE_LARGE_PAGE   1  
EXTERN_C BOOLEAN InitLargePages();
EptCommonEntry* GetPDEByGpa_ForLargePage(ULONG_PTR addr);