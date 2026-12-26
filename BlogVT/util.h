#pragma once
#include<ntifs.h>
EXTERN_C BOOLEAN IsPhysicalRangeInRam(PPHYSICAL_MEMORY_RANGE memRanges,
	ULONG64 PhysicalAddress,
	SIZE_T Size
);
EXTERN_C BOOLEAN isHaveHypervisor();