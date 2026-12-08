#pragma once
#include<ntifs.h>
#include<intrin.h>
#include"ia32.h"

#define Log(format, ...) DbgPrintEx(DPFLTR_IHVDRIVER_ID,DPFLTR_ERROR_LEVEL,"[+]  " format "\n",##__VA_ARGS__)
#define LogErr(format, ...) DbgPrintEx(DPFLTR_IHVDRIVER_ID,DPFLTR_ERROR_LEVEL,"[-]  " format "\n",##__VA_ARGS__)

EXTERN_C
NTKERNELAPI
_IRQL_requires_(DISPATCH_LEVEL)
_IRQL_requires_same_
VOID
KeSignalCallDpcDone(
	_In_ PVOID SystemArgument1
);

EXTERN_C
NTKERNELAPI
_IRQL_requires_(DISPATCH_LEVEL)
_IRQL_requires_same_
LOGICAL
KeSignalCallDpcSynchronize(
	_In_ PVOID SystemArgument2
);

EXTERN_C
NTKERNELAPI
_IRQL_requires_max_(APC_LEVEL)
_IRQL_requires_min_(PASSIVE_LEVEL)
_IRQL_requires_same_
VOID
KeGenericCallDpc(
	_In_ PKDEFERRED_ROUTINE Routine,
	_In_opt_ PVOID Context
);

EXTERN_C NTKERNELAPI
NTSTATUS
IoCreateDriver(
	_In_opt_ PUNICODE_STRING DriverName,
	_In_ PDRIVER_INITIALIZE InitializationFunction
);//未导出
VOID NTAPI IoDeleteDriver(
	_In_ PDRIVER_OBJECT DriverObject
);//未导出
NTKERNELAPI PVOID NTAPI RtlFindExportedRoutineByName(_In_ PVOID ImageBase, _In_ PCCH RoutineName);//未导出
NTSTATUS ZwQuerySystemInformation(ULONG InfoClass, PVOID Buffer, ULONG length, PULONG ReturnLength);//未导出
NTKERNELAPI PPEB  PsGetProcessPeb(IN PEPROCESS process);//未导出
BOOLEAN CheckVTSupport();
BOOLEAN CheckVTEnable();
PVOID kmalloc(ULONG_PTR size);
void kfree(PVOID p);