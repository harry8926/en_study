// License checks, requests and imports.
// Member definitions included inside App.

void checkLicense() {
    bool ok = refreshLicense();
    if (!picking && (!ok || !entitlement.permits(language()))) {
        editing = false;
        room.visible = false;
        picking = true;
        pickerMessage = ok ? uiText(IDS_LICENSE_CHANGED) : licenseError;
    }
}

void exportRequest() {
    wchar_t path[MAX_PATH] = {};
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof dialog;
    dialog.hwndOwner = window;
    const wstring filter = fileFilter(IDS_FILTER_MODEL_REQUEST);
    dialog.lpstrFilter = filter.c_str();
    dialog.lpstrDefExt = L"req";
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT;
    if (!GetSaveFileNameW(&dialog))
        return;
    try {
        licensing::DeviceKey().exportRequest(entitlement.id(), path);
        licenseMessage = uiText(IDS_SEND_REQUEST_FILE);
    } catch (const exception &e) {
        licenseMessage = wide(e.what());
    }
    sync();
}

void importLicense() {
    wchar_t path[FILE_PATH_MAX_LETTERS] = {};
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof dialog;
    dialog.hwndOwner = window;
    const wstring filter = fileFilter(IDS_FILTER_LICENSE);
    dialog.lpstrFilter = filter.c_str();
    dialog.lpstrFile = path;
    dialog.nMaxFile = _countof(path);
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT;
    if (!GetOpenFileNameW(&dialog))
        return;
    try {
        entitlement.activate(path);
        licenseError.clear();
        picking = true;
        SetFocus(get(ContinuePractice));
        licenseMessage = uiText(IDS_ACTIVATION_COMPLETE);
    } catch (const exception &e) {
        licenseMessage = wide(e.what());
    }
    sync();
}
