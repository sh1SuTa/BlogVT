#pragma once
#include<ntifs.h>

EXTERN_C BOOLEAN call_kernel_function(void* kernel_function_address);
EXTERN_C NTSTATUS hook_handler(PVOID called_param);