#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeFileSystem : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeFileSystem,
        IHutaoNativeFileSystem2,
        IHutaoNativeFileSystem3,
        IHutaoNativeFileSystem4,
        IHutaoNativeFileSystem5,
        IHutaoNativeFileSystem6>
    {
    public:
        HRESULT __stdcall RenameItem(PCWSTR filePath, PCWSTR newName) override;
        HRESULT __stdcall RenameItemWithOptions(PCWSTR filePath, PCWSTR newName, long flags) override;
        HRESULT __stdcall MoveItem(PCWSTR oldPath, PCWSTR newFolder) override;
        HRESULT __stdcall MoveItemWithOptions(PCWSTR oldPath, PCWSTR newFolder, long flags) override;
        HRESULT __stdcall MoveItemWithName(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name) override;
        HRESULT __stdcall MoveItemWithNameAndOptions(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name, long flags) override;
        HRESULT __stdcall CopyItem(PCWSTR oldPath, PCWSTR newFolder) override;
        HRESULT __stdcall CopyItemWithOptions(PCWSTR oldPath, PCWSTR newFolder, long flags) override;
        HRESULT __stdcall CopyItemWithName(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name) override;
        HRESULT __stdcall CopyItemWithNameAndOptions(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name, long flags) override;
        HRESULT __stdcall DeleteItem(PCWSTR filePath) override;
        HRESULT __stdcall DeleteItemWithOptions(PCWSTR filePath, long flags) override;

        HRESULT __stdcall CreateLink(PCWSTR fileLocation, PCWSTR arguments, PCWSTR iconLocation, PCWSTR fileName) override;

        HRESULT __stdcall PickFile(HWND hwnd, PCWSTR title, PCWSTR defaultFileName, PCWSTR fileFilterName, PCWSTR fileFilterType, BOOL* picked, IHutaoString** path) override;
        HRESULT __stdcall SaveFile(HWND hwnd, PCWSTR title, PCWSTR defaultFileName, PCWSTR fileFilterName, PCWSTR fileFilterType, BOOL* picked, IHutaoString** path) override;
        HRESULT __stdcall PickFolder(HWND hwnd, PCWSTR title, BOOL* picked, IHutaoString** path) override;

        HRESULT __stdcall CopyFileAllowDecryptedDestination(PCWSTR existingFileName, PCWSTR newFileName, BOOL overwrite) override;

        HRESULT __stdcall ResolveLink(PCWSTR lnkPath, IHutaoString** targetPath) override;

        HRESULT __stdcall CreateLinkWithAppUserModelId(PCWSTR fileLocation, PCWSTR arguments, PCWSTR iconLocation, PCWSTR fileName, PCWSTR appUserModelId) override;

    private:
        static HRESULT RenameItemCore(PCWSTR filePath, PCWSTR newName, long flags);
        static HRESULT MoveItemCore(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name, long flags);
        static HRESULT CopyItemCore(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name, long flags);
        static HRESULT DeleteItemCore(PCWSTR filePath, long flags);
        static HRESULT SetDesktopAsStartupLocation(IFileDialog* dialog);
        static HRESULT ShowDialog(IFileDialog* dialog, HWND hwnd, BOOL* picked, IHutaoString** path);
        static HRESULT CreateLinkCore(PCWSTR fileLocation, PCWSTR arguments, PCWSTR iconLocation, PCWSTR fileName, PCWSTR appUserModelId);
    };
}

