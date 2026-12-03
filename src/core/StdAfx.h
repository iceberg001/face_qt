#pragma once

// 公共基础头文件：替代原 Duilib 工程的 StdAfx.h，仅保留后端代码需要的 Windows / STL 依赖。
// Qt UI 文件各自包含所需 Qt 头文件，不依赖 DuiLib。

#define WIN32_LEAN_AND_MEAN
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define SAFE_RELEASE(p) { if (p) { (p)->Release(); (p) = NULL; } }

#include <windows.h>
#include <objbase.h>
#include <commctrl.h>
#include <tchar.h>
#include <direct.h>
#include <sys/stat.h>
#include <cstdio>
#include <cmath>
#include <ctime>
#include <cstring>

#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <algorithm>

using std::string;
using std::wstring;
using std::vector;
using std::map;
