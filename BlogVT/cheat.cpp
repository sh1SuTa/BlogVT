#include"def.h"
#include"Memory.h"
#include"game.h"
#include"cheat.h"
void radarCheat(PEPROCESS process) {
	//获取client.dll模块基址
	static ULONG64 client_base = get_module_base_x64(process, RTL_CONSTANT_STRING(L"client.dll"));
	readprocessmemory(process, (PVOID)client_base, NULL, 8);
}
BOOLEAN IsClientDll(PUNICODE_STRING FullImageName, UNICODE_STRING targetName)
{
    if (FullImageName == nullptr ||
        FullImageName->Buffer == nullptr ||
        FullImageName->Length == 0)
    {
        return FALSE;
    }

    USHORT charCount = FullImageName->Length / sizeof(WCHAR);

    // 找到最后一个路径分隔符
    USHORT start = 0;

    for (USHORT i = 0; i < charCount; i++)
    {
        if (FullImageName->Buffer[i] == L'\\' ||
            FullImageName->Buffer[i] == L'/')
        {
            start = i + 1;
        }
    }

    UNICODE_STRING baseName;
    baseName.Buffer = FullImageName->Buffer + start;
    baseName.Length = (charCount - start) * sizeof(WCHAR);
    baseName.MaximumLength = baseName.Length;

    

    return RtlEqualUnicodeString(
        &baseName,
        &targetName,
        TRUE
    );
}
VOID ImageLoadNotify(   PUNICODE_STRING FullImageName,
    HANDLE ProcessId,
    PIMAGE_INFO ImageInfo
)
{
    if (ProcessId == nullptr ||  FullImageName == nullptr ||
        FullImageName->Buffer == nullptr || ImageInfo == nullptr || ProcessId != game::g_ProcessId)
    {
        return;
    }

    // 只关注用户态映像
    if (ImageInfo->SystemModeImage)
    {
        return;
    }


	Log("Loaded Image: %wZ", FullImageName);
    Log("Image Base: %p", ImageInfo->ImageBase);
    Log("Image Size: %llu", (ULONG64)ImageInfo->ImageSize);
}