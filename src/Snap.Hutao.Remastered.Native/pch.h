#pragma once

#include <Windows.h>
#include <unknwn.h>
#include <hstring.h>
#include <netfw.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <commctrl.h>
#include <taskschd.h>
#include <appmodel.h>
#include <lmcons.h>
#include <sddl.h>
#include <winioctl.h>
#include <propvarutil.h>
#include <propsys.h>

#include <wil/com.h>
#include <wil/registry.h>
#include <wil/resource.h>
#include <wil/result.h>

#include <wrl/client.h>
#include <wrl/implements.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <intrin.h>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "types.h"
#include "FailureInfo.h"
#include "HutaoNativeInterfaces.h"
