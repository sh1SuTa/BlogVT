// GuestRing3.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include <iostream>
#include"UserVmcall.h"

int main()
{
    ULONG_PTR result = UserVmcall(0, 100, 200);
    std::cout << "result=" << result << std::endl;
}

