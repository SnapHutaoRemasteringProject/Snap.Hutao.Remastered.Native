#include "pch.h"
#include "FrameworkTheming.h"

#include <atomic>

namespace hutao
{
    namespace
    {
        DXamlInstanceStorageGetValueFunc g_dxamlInstanceStorageGetValue = nullptr;
        FrameworkThemingOnThemeChangedFunc g_frameworkThemingOnThemeChanged = nullptr;

        std::atomic<HRESULT> g_initializationResult{ E_PENDING };
        INIT_ONCE g_initOnce = INIT_ONCE_STATIC_INIT;

        bool ReadUint32At(const uint8_t* base, size_t imageSize, size_t offset, uint32_t& value)
        {
            if (offset + sizeof(uint32_t) > imageSize)
            {
                return false;
            }

            value = *reinterpret_cast<const uint32_t*>(base + offset);
            return true;
        }

        HMODULE GetMuxModule()
        {
            static HMODULE module = []
            {
                HMODULE loaded = GetModuleHandleW(L"microsoft.ui.xaml.dll");
                if (!loaded)
                {
                    loaded = LoadLibraryW(L"microsoft.ui.xaml.dll");
                }

                return loaded;
            }();

            return module;
        }

        DWORD GetImageSize(HMODULE module)
        {
            if (!module)
            {
                return 0;
            }

            const auto* dosHeader = reinterpret_cast<PIMAGE_DOS_HEADER>(module);
            if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE)
            {
                return 0;
            }

            const auto* ntHeaders = reinterpret_cast<PIMAGE_NT_HEADERS64>(
                reinterpret_cast<uint8_t*>(module) + dosHeader->e_lfanew);
            if (ntHeaders->Signature != IMAGE_NT_SIGNATURE)
            {
                return 0;
            }

            return ntHeaders->OptionalHeader.SizeOfImage;
        }

        const uint8_t* FindPattern(
            const uint8_t* haystack,
            size_t haystackSize,
            const uint8_t* needle,
            size_t needleSize)
        {
            if (!haystack || !needle || needleSize == 0 || haystackSize < needleSize)
            {
                return nullptr;
            }

            for (size_t i = 0; i <= haystackSize - needleSize; ++i)
            {
                if (memcmp(haystack + i, needle, needleSize) == 0)
                {
                    return haystack + i;
                }
            }

            return nullptr;
        }

        HRESULT InitializeFrameworkThemingFunctions()
        {
            HMODULE mux = GetMuxModule();
            RETURN_HR_IF_MSG(HRESULT_FROM_WIN32(ERROR_MOD_NOT_FOUND), !mux, "microsoft.ui.xaml.dll not found.");

            const DWORD imageSize = GetImageSize(mux);
            RETURN_HR_IF_MSG(E_FAIL, imageSize == 0, "Failed to get the image size of microsoft.ui.xaml.dll.");

            const auto* moduleBase = reinterpret_cast<const uint8_t*>(mux);

            static const uint8_t patternFrameworkThemingOnThemeChanged[] = {
                0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18,
                0x48, 0x89, 0x74, 0x24, 0x20, 0x57, 0x41, 0x56, 0x41, 0x57,
                0x48, 0x83, 0xEC, 0x20, 0xF6, 0x05
            };

            const uint8_t* foundOnThemeChanged = nullptr;
            size_t iteration = 0;
            while (imageSize - iteration >= sizeof(patternFrameworkThemingOnThemeChanged))
            {
                const uint8_t* candidate = FindPattern(
                    moduleBase + iteration,
                    imageSize - iteration,
                    patternFrameworkThemingOnThemeChanged,
                    sizeof(patternFrameworkThemingOnThemeChanged));

                if (!candidate)
                {
                    break;
                }

                const size_t matchOffset = candidate - moduleBase;
                if (matchOffset + 30 < imageSize)
                {
                    if ((imageSize - matchOffset) != 30 && *(moduleBase + matchOffset + 30) == 8)
                    {
                        foundOnThemeChanged = candidate;
                        break;
                    }
                }

                iteration = matchOffset + 31;
            }

            RETURN_HR_IF_MSG(hutao::E_NOT_FOUND_HRESULT, !foundOnThemeChanged,
                "FrameworkTheming::OnThemeChanged pattern not found.");
            g_frameworkThemingOnThemeChanged =
                reinterpret_cast<FrameworkThemingOnThemeChangedFunc>(const_cast<uint8_t*>(foundOnThemeChanged));

            RETURN_HR_IF_MSG(E_FAIL, imageSize < 0x40, "Invalid module image.");

            uint32_t e_lfanew = 0;
            RETURN_HR_IF_MSG(E_FAIL, !ReadUint32At(moduleBase, imageSize, 0x3C, e_lfanew),
                "Failed to read module headers.");

            uint32_t regionSize = 0;
            RETURN_HR_IF_MSG(E_FAIL, !ReadUint32At(moduleBase, imageSize, static_cast<size_t>(e_lfanew) + 80, regionSize),
                "Failed to read module headers.");

            static const uint8_t patternDXamlInstanceStorageGetValue[] = {
                0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x8B, 0x0D
            };

            RETURN_HR_IF_MSG(hutao::E_NOT_FOUND_HRESULT, regionSize < sizeof(patternDXamlInstanceStorageGetValue),
                "Failed to locate DXamlInstanceStorage::GetValue(void** phValue).");

            const uint8_t* foundGetValue = FindPattern(
                moduleBase,
                regionSize,
                patternDXamlInstanceStorageGetValue,
                sizeof(patternDXamlInstanceStorageGetValue));

            RETURN_HR_IF_MSG(hutao::E_NOT_FOUND_HRESULT, !foundGetValue,
                "Failed to locate DXamlInstanceStorage::GetValue(void** phValue).");
            g_dxamlInstanceStorageGetValue =
                reinterpret_cast<DXamlInstanceStorageGetValueFunc>(const_cast<uint8_t*>(foundGetValue));

            return S_OK;
        }

        HRESULT EnsureInitialized()
        {
            BOOL pending = FALSE;
            RETURN_LAST_ERROR_IF_MSG(!InitOnceBeginInitialize(&g_initOnce, 0, &pending, nullptr),
                "InitOnceBeginInitialize failed.");

            if (pending)
            {
                const HRESULT hr = InitializeFrameworkThemingFunctions();
                g_initializationResult = hr;

                RETURN_LAST_ERROR_IF_MSG(!InitOnceComplete(&g_initOnce, 0, nullptr),
                    "InitOnceComplete failed.");
                return hr;
            }

            return g_initializationResult.load();
        }
    }

    HRESULT SetTheme(Theme theme)
        {
            RETURN_HR_IF_MSG(E_INVALIDARG, (static_cast<unsigned char>(theme) & 0x03) > 0x02,
                "Invalid theme value.");

            RETURN_IF_FAILED_MSG(EnsureInitialized(), "InitializeFrameworkThemingFunctions failed.");

            RETURN_HR_IF_NULL_MSG(E_UNEXPECTED, g_dxamlInstanceStorageGetValue,
                "DXamlInstanceStorage::GetValue is not initialized.");
            RETURN_HR_IF_NULL_MSG(E_UNEXPECTED, g_frameworkThemingOnThemeChanged,
                "FrameworkTheming::OnThemeChanged is not initialized.");

            DXamlCoreAbi* xamlCore = nullptr;
            RETURN_IF_FAILED_MSG(g_dxamlInstanceStorageGetValue(&xamlCore),
                "DXamlInstanceStorageGetValue failed.");
            RETURN_HR_IF_NULL_MSG(E_UNEXPECTED, xamlCore, "DXamlCore instance not found.");

            auto* coreService = reinterpret_cast<CCoreServiceAbi*>(
                reinterpret_cast<uint64_t*>(xamlCore) + 8);

            const uint64_t coreServiceThis = *reinterpret_cast<uint64_t*>(coreService);
            auto* theming = *reinterpret_cast<FrameworkThemingAbi**>(coreServiceThis + 0x670);

            RETURN_HR_IF_MSG(E_HANDLE, !theming, "FrameworkTheming instance not found.");

            auto* themePtr = reinterpret_cast<unsigned char*>(theming);
            themePtr[0x50] = static_cast<unsigned char>(theme);

            RETURN_IF_FAILED_MSG(g_frameworkThemingOnThemeChanged(theming, TRUE),
                "FrameworkTheming::OnThemeChanged failed.");
            return S_OK;
        }

}

DLL_EXPORT HRESULT __stdcall FrameworkThemingSetTheme(hutao::Theme theme)
{
    return hutao::SetTheme(theme);
}

