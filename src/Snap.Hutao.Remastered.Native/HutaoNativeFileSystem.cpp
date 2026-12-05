#include "pch.h"
#include "HutaoNativeFileSystem.h"
#include "HutaoString.h"

#include <propkey.h>

#pragma comment(lib, "propsys.lib")

namespace hutao
{
    namespace
    {
        // FOF_ALLOWUNDO | FOF_NOCONFIRMMKDIR, matching the original default behaviour.
        constexpr DWORD DEFAULT_FILE_OPERATION_FLAGS = 0x240;

        HRESULT CreateShellItem(PCWSTR path, wil::com_ptr<IShellItem>& item)
        {
            item.reset();
            return SHCreateItemFromParsingName(path, nullptr, IID_PPV_ARGS(item.put()));
        }

        HRESULT SetFileName(IFileDialog* dialog, PCWSTR name)
        {
            if (name && *name)
            {
                RETURN_IF_FAILED_MSG(dialog->SetFileName(name), "Failed to set the file name.");
            }

            return S_OK;
        }
    }

    HRESULT HutaoNativeFileSystem::RenameItemCore(PCWSTR filePath, PCWSTR newName, long flags)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, filePath, "The argument 'filePath' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, newName, "The argument 'newName' must not be null.");

        wil::com_ptr<IFileOperation> operation;
        RETURN_IF_FAILED_MSG(
            CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(operation.put())),
            "Failed to create FileOperation.");

        RETURN_IF_FAILED_MSG(operation->SetOperationFlags(static_cast<DWORD>(flags)), "Invalid options.");

        wil::com_ptr<IShellItem> item;
        RETURN_IF_FAILED_MSG(CreateShellItem(filePath, item), "Failed to create ShellItem.");

        RETURN_IF_FAILED_MSG(operation->RenameItem(item.get(), newName, nullptr), "Rename operation is invalid.");
        RETURN_IF_FAILED_MSG(operation->PerformOperations(), "Failed to perform operation.");
        return S_OK;
    }

    HRESULT HutaoNativeFileSystem::MoveItemCore(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name, long flags)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, oldPath, "The argument 'oldPath' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, newFolder, "The argument 'newFolder' must not be null.");

        wil::com_ptr<IFileOperation> operation;
        RETURN_IF_FAILED_MSG(
            CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(operation.put())),
            "Failed to create FileOperation.");

        RETURN_IF_FAILED_MSG(operation->SetOperationFlags(static_cast<DWORD>(flags)), "Invalid options.");

        wil::com_ptr<IShellItem> source;
        RETURN_IF_FAILED_MSG(CreateShellItem(oldPath, source), "Failed to create the source ShellItem.");

        wil::com_ptr<IShellItem> destination;
        RETURN_IF_FAILED_MSG(CreateShellItem(newFolder, destination), "Failed to create the destination ShellItem.");

        RETURN_IF_FAILED_MSG(operation->MoveItem(source.get(), destination.get(), name, nullptr), "Move operation is invalid.");
        RETURN_IF_FAILED_MSG(operation->PerformOperations(), "Failed to perform operation.");
        return S_OK;
    }

    HRESULT HutaoNativeFileSystem::CopyItemCore(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name, long flags)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, oldPath, "The argument 'oldPath' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, newFolder, "The argument 'newFolder' must not be null.");

        wil::com_ptr<IFileOperation> operation;
        RETURN_IF_FAILED_MSG(
            CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(operation.put())),
            "Failed to create FileOperation.");

        RETURN_IF_FAILED_MSG(operation->SetOperationFlags(static_cast<DWORD>(flags)), "Invalid options.");

        wil::com_ptr<IShellItem> source;
        RETURN_IF_FAILED_MSG(CreateShellItem(oldPath, source), "Failed to create the source ShellItem.");

        wil::com_ptr<IShellItem> destination;
        RETURN_IF_FAILED_MSG(CreateShellItem(newFolder, destination), "Failed to create the destination ShellItem.");

        RETURN_IF_FAILED_MSG(operation->CopyItem(source.get(), destination.get(), name, nullptr), "Copy operation is invalid.");
        RETURN_IF_FAILED_MSG(operation->PerformOperations(), "Failed to perform operation.");
        return S_OK;
    }

    HRESULT HutaoNativeFileSystem::DeleteItemCore(PCWSTR filePath, long flags)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, filePath, "The argument 'filePath' must not be null.");

        wil::com_ptr<IFileOperation> operation;
        RETURN_IF_FAILED_MSG(
            CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(operation.put())),
            "Failed to create FileOperation.");

        RETURN_IF_FAILED_MSG(operation->SetOperationFlags(static_cast<DWORD>(flags)), "Invalid options.");

        wil::com_ptr<IShellItem> item;
        RETURN_IF_FAILED_MSG(CreateShellItem(filePath, item), "Failed to create ShellItem.");

        RETURN_IF_FAILED_MSG(operation->DeleteItem(item.get(), nullptr), "Delete operation is invalid.");
        RETURN_IF_FAILED_MSG(operation->PerformOperations(), "Failed to perform operation.");
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeFileSystem::RenameItem(PCWSTR filePath, PCWSTR newName)
    {
        return RenameItemCore(filePath, newName, DEFAULT_FILE_OPERATION_FLAGS);
    }

    HRESULT __stdcall HutaoNativeFileSystem::RenameItemWithOptions(PCWSTR filePath, PCWSTR newName, long flags)
    {
        return RenameItemCore(filePath, newName, flags);
    }

    HRESULT __stdcall HutaoNativeFileSystem::MoveItem(PCWSTR oldPath, PCWSTR newFolder)
    {
        return MoveItemCore(oldPath, newFolder, nullptr, DEFAULT_FILE_OPERATION_FLAGS);
    }

    HRESULT __stdcall HutaoNativeFileSystem::MoveItemWithOptions(PCWSTR oldPath, PCWSTR newFolder, long flags)
    {
        return MoveItemCore(oldPath, newFolder, nullptr, flags);
    }

    HRESULT __stdcall HutaoNativeFileSystem::MoveItemWithName(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name)
    {
        return MoveItemCore(oldPath, newFolder, name, DEFAULT_FILE_OPERATION_FLAGS);
    }

    HRESULT __stdcall HutaoNativeFileSystem::MoveItemWithNameAndOptions(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name, long flags)
    {
        return MoveItemCore(oldPath, newFolder, name, flags);
    }

    HRESULT __stdcall HutaoNativeFileSystem::CopyItem(PCWSTR oldPath, PCWSTR newFolder)
    {
        return CopyItemCore(oldPath, newFolder, nullptr, DEFAULT_FILE_OPERATION_FLAGS);
    }

    HRESULT __stdcall HutaoNativeFileSystem::CopyItemWithOptions(PCWSTR oldPath, PCWSTR newFolder, long flags)
    {
        return CopyItemCore(oldPath, newFolder, nullptr, flags);
    }

    HRESULT __stdcall HutaoNativeFileSystem::CopyItemWithName(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name)
    {
        return CopyItemCore(oldPath, newFolder, name, DEFAULT_FILE_OPERATION_FLAGS);
    }

    HRESULT __stdcall HutaoNativeFileSystem::CopyItemWithNameAndOptions(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name, long flags)
    {
        return CopyItemCore(oldPath, newFolder, name, flags);
    }

    HRESULT __stdcall HutaoNativeFileSystem::DeleteItem(PCWSTR filePath)
    {
        return DeleteItemCore(filePath, DEFAULT_FILE_OPERATION_FLAGS);
    }

    HRESULT __stdcall HutaoNativeFileSystem::DeleteItemWithOptions(PCWSTR filePath, long flags)
    {
        return DeleteItemCore(filePath, flags);
    }

    HRESULT HutaoNativeFileSystem::CreateLinkCore(
        PCWSTR fileLocation,
        PCWSTR arguments,
        PCWSTR iconLocation,
        PCWSTR fileName,
        PCWSTR appUserModelId)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, fileLocation, "The argument 'fileLocation' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, fileName, "The argument 'fileName' must not be null.");

        wil::com_ptr<IShellLinkW> shellLink;
        RETURN_IF_FAILED_MSG(
            CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_ALL, IID_PPV_ARGS(shellLink.put())),
            "Failed to create ShellLink.");

        RETURN_IF_FAILED_MSG(shellLink->SetPath(fileLocation), "Failed to set path.");
        RETURN_IF_FAILED_MSG(shellLink->SetArguments(arguments ? arguments : L""), "Failed to set arguments.");
        RETURN_IF_FAILED_MSG(shellLink->SetShowCmd(SW_SHOWNORMAL), "Failed to set show command.");
        if (iconLocation && *iconLocation)
        {
            RETURN_IF_FAILED_MSG(shellLink->SetIconLocation(iconLocation, 0), "Failed to set icon location.");
        }

        if (appUserModelId && *appUserModelId)
        {
            wil::com_ptr<IPropertyStore> propertyStore;
            RETURN_IF_FAILED_MSG(
                shellLink->QueryInterface(IID_PPV_ARGS(propertyStore.put())),
                "Failed to get IPropertyStore.");

            PROPVARIANT value{};
            RETURN_IF_FAILED_MSG(
                InitPropVariantFromString(appUserModelId, &value),
                "Failed to create the AppUserModelId property value.");
            auto clearValue = wil::scope_exit([&] { PropVariantClear(&value); });

            RETURN_IF_FAILED_MSG(
                propertyStore->SetValue(PKEY_AppUserModel_ID, value),
                "Failed to set the AppUserModelId property.");
            RETURN_IF_FAILED_MSG(propertyStore->Commit(), "Failed to commit the property store.");
        }

        wil::com_ptr<IPersistFile> persistFile;
        RETURN_IF_FAILED_MSG(
            shellLink->QueryInterface(IID_PPV_ARGS(persistFile.put())),
            "Failed to get IPersistFile.");

        RETURN_IF_FAILED_MSG(persistFile->Save(fileName, FALSE), "Failed to save the shortcut.");
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeFileSystem::CreateLink(PCWSTR fileLocation, PCWSTR arguments, PCWSTR iconLocation, PCWSTR fileName)
    {
        return CreateLinkCore(fileLocation, arguments, iconLocation, fileName, nullptr);
    }

    HRESULT __stdcall HutaoNativeFileSystem::CreateLinkWithAppUserModelId(
        PCWSTR fileLocation,
        PCWSTR arguments,
        PCWSTR iconLocation,
        PCWSTR fileName,
        PCWSTR appUserModelId)
    {
        return CreateLinkCore(fileLocation, arguments, iconLocation, fileName, appUserModelId);
    }

    HRESULT HutaoNativeFileSystem::SetDesktopAsStartupLocation(IFileDialog* dialog)
    {
        // The original only logs failures here and always lets the dialog open.
        wil::com_ptr<IShellItem> desktop;
        HRESULT hr = SHGetKnownFolderItem(
            FOLDERID_Desktop,
            KF_FLAG_CREATE | KF_FLAG_NO_APPCONTAINER_REDIRECTION,
            nullptr,
            IID_PPV_ARGS(desktop.put()));

        if (SUCCEEDED(hr))
        {
            hr = dialog->SetFolder(desktop.get());
        }

        if (FAILED(hr))
        {
            LOG_HR_MSG(hr, "Failed to set the desktop as the startup location.");
        }

        return S_OK;
    }

    HRESULT HutaoNativeFileSystem::ShowDialog(IFileDialog* dialog, HWND hwnd, BOOL* picked, IHutaoString** path)
    {
        *picked = FALSE;

        const HRESULT showResult = dialog->Show(hwnd);
        if (showResult == HRESULT_FROM_WIN32(ERROR_CANCELLED))
        {
            *path = HutaoString::MakeEmpty().detach();
            return S_OK;
        }
        RETURN_IF_FAILED_MSG(showResult, "Failed to show the file dialog.");

        *picked = TRUE;

        wil::com_ptr<IShellItem> resultItem;
        RETURN_IF_FAILED_MSG(dialog->GetResult(resultItem.put()), "Failed to get the dialog result.");

        wil::unique_cotaskmem_string filePath;
        RETURN_IF_FAILED_MSG(
            resultItem->GetDisplayName(SIGDN_FILESYSPATH, filePath.put()),
            "Failed to get the display name.");

        *path = HutaoString::MakeFromCoTaskMem(std::move(filePath)).detach();
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeFileSystem::PickFile(
        HWND hwnd,
        PCWSTR title,
        PCWSTR defaultFileName,
        PCWSTR fileFilterName,
        PCWSTR fileFilterType,
        BOOL* picked,
        IHutaoString** path)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, picked, "The argument 'picked' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, path, "The argument 'path' must not be null.");

        wil::com_ptr<IFileOpenDialog> dialog;
        RETURN_IF_FAILED_MSG(
            CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_PPV_ARGS(dialog.put())),
            "Failed to create FileOpenDialog.");

        DWORD options = 0;
        RETURN_IF_FAILED_MSG(dialog->GetOptions(&options), "Failed to get options.");
        RETURN_IF_FAILED_MSG(
            dialog->SetOptions(options | FOS_NOTESTFILECREATE | FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR),
            "Failed to set options.");

        RETURN_IF_FAILED(SetDesktopAsStartupLocation(dialog.get()));

        if (title && *title)
        {
            RETURN_IF_FAILED_MSG(dialog->SetTitle(title), "Failed to set title.");
        }
        RETURN_IF_FAILED(SetFileName(dialog.get(), defaultFileName));

        if (fileFilterName && *fileFilterName && fileFilterType && *fileFilterType)
        {
            const COMDLG_FILTERSPEC spec{ fileFilterName, fileFilterType };
            RETURN_IF_FAILED_MSG(dialog->SetFileTypes(1, &spec), "Failed to set file types.");
        }

        return ShowDialog(dialog.get(), hwnd, picked, path);
    }

    HRESULT __stdcall HutaoNativeFileSystem::SaveFile(
        HWND hwnd,
        PCWSTR title,
        PCWSTR defaultFileName,
        PCWSTR fileFilterName,
        PCWSTR fileFilterType,
        BOOL* picked,
        IHutaoString** path)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, picked, "The argument 'picked' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, path, "The argument 'path' must not be null.");

        wil::com_ptr<IFileSaveDialog> dialog;
        RETURN_IF_FAILED_MSG(
            CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_ALL, IID_PPV_ARGS(dialog.put())),
            "Failed to create FileSaveDialog.");

        DWORD options = 0;
        RETURN_IF_FAILED_MSG(dialog->GetOptions(&options), "Failed to get options.");
        RETURN_IF_FAILED_MSG(
            dialog->SetOptions(options | FOS_OVERWRITEPROMPT | FOS_NOTESTFILECREATE | FOS_FORCEFILESYSTEM | FOS_STRICTFILETYPES | FOS_NOCHANGEDIR),
            "Failed to set options.");

        RETURN_IF_FAILED(SetDesktopAsStartupLocation(dialog.get()));

        if (title && *title)
        {
            RETURN_IF_FAILED_MSG(dialog->SetTitle(title), "Failed to set title.");
        }
        RETURN_IF_FAILED(SetFileName(dialog.get(), defaultFileName));

        if (fileFilterName && *fileFilterName && fileFilterType && *fileFilterType)
        {
            const COMDLG_FILTERSPEC spec{ fileFilterName, fileFilterType };
            RETURN_IF_FAILED_MSG(dialog->SetFileTypes(1, &spec), "Failed to set file types.");
        }

        return ShowDialog(dialog.get(), hwnd, picked, path);
    }

    HRESULT __stdcall HutaoNativeFileSystem::PickFolder(HWND hwnd, PCWSTR title, BOOL* picked, IHutaoString** path)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, picked, "The argument 'picked' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, path, "The argument 'path' must not be null.");

        wil::com_ptr<IFileOpenDialog> dialog;
        RETURN_IF_FAILED_MSG(
            CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_PPV_ARGS(dialog.put())),
            "Failed to create FileOpenDialog.");

        DWORD options = 0;
        RETURN_IF_FAILED_MSG(dialog->GetOptions(&options), "Failed to get options.");
        RETURN_IF_FAILED_MSG(
            dialog->SetOptions(options | FOS_NOTESTFILECREATE | FOS_FORCEFILESYSTEM | FOS_PICKFOLDERS | FOS_NOCHANGEDIR),
            "Failed to set options.");

        RETURN_IF_FAILED(SetDesktopAsStartupLocation(dialog.get()));

        if (title && *title)
        {
            RETURN_IF_FAILED_MSG(dialog->SetTitle(title), "Failed to set title.");
        }

        return ShowDialog(dialog.get(), hwnd, picked, path);
    }

    HRESULT __stdcall HutaoNativeFileSystem::CopyFileAllowDecryptedDestination(
        PCWSTR existingFileName,
        PCWSTR newFileName,
        BOOL overwrite)
    {
        RETURN_HR_IF_MSG(E_INVALIDARG, existingFileName == nullptr || *existingFileName == L'\0',
            "The parameter existingFileName must not be null or empty.");
        RETURN_HR_IF_MSG(E_INVALIDARG, newFileName == nullptr || *newFileName == L'\0',
            "The parameter newFileName must not be null or empty.");
        RETURN_HR_IF_MSG(HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED), wcslen(existingFileName) > MAX_PATH,
            "The length of existingFileName must not exceed MAX_PATH.");
        RETURN_HR_IF_MSG(HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED), wcslen(newFileName) > MAX_PATH,
            "The length of newFileName must not exceed MAX_PATH.");

        const DWORD flags = COPY_FILE_ALLOW_DECRYPTED_DESTINATION | (overwrite ? 0 : COPY_FILE_FAIL_IF_EXISTS);
        RETURN_LAST_ERROR_IF_MSG(!CopyFileExW(existingFileName, newFileName, nullptr, nullptr, nullptr, flags),
            "Failed to copy file.");
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeFileSystem::ResolveLink(PCWSTR lnkPath, IHutaoString** targetPath)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, lnkPath, "The argument 'lnkPath' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, targetPath, "The argument 'targetPath' must not be null.");
        *targetPath = nullptr;

        wil::com_ptr<IShellLinkW> shellLink;
        if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_ALL, IID_PPV_ARGS(shellLink.put()))))
        {
            return S_OK;
        }

        wil::com_ptr<IPersistFile> persistFile;
        if (FAILED(shellLink->QueryInterface(IID_PPV_ARGS(persistFile.put()))))
        {
            return S_OK;
        }

        if (FAILED(persistFile->Load(lnkPath, 0)))
        {
            return S_OK;
        }

        if (FAILED(shellLink->Resolve(nullptr, SLR_NO_UI)))
        {
            return S_OK;
        }

        wchar_t buffer[MAX_PATH]{};
        if (SUCCEEDED(shellLink->GetPath(buffer, MAX_PATH, nullptr, SLGP_RAWPATH)) && buffer[0] != L'\0')
        {
            *targetPath = HutaoString::Make(buffer).detach();
        }

        return S_OK;
    }
}


