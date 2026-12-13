#pragma once
#include<intrin.h>

#include"ia32.h"
EXTERN_C	BOOLEAN checkWait_for_SIPI();
EXTERN_C BOOLEAN checkIsBsp(ULONG index);
BOOLEAN supIsLA57Enabled();