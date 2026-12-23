// License checks, requests and imports.
// Member definitions included inside App.

void checkLicense() {
    bool ok = refreshLicense();
    if (!picking && (!ok || !entitlement.permits(language()))) {
        editing = false;
        room.visible = false;
        picking = true;
        pickerMessage = ok ? L"Your license has changed. Choose an available language." : licenseError;
    }
}

void exportRequest() {
    wchar_t path[MAX_PATH] = {};
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof dialog;
    dialog.hwndOwner = window;
    dialog.lpstrFilter = L"Model request (*.req)\0*.req\0";
    dialog.lpstrDefExt = L"req";
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT;
    if (!GetSaveFileNameW(&dialog))
        return;
    try {
        licensing::DeviceKey().exportRequest(entitlement.id(), path);
        licenseMessage = L"Send the .req file to your license issuer for encrypted models.";
    } catch (const exception &e) {
        licenseMessage = wide(e.what());
    }
    sync();
}

void importLicense() {
    wchar_t path[32768] = {};
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof dialog;
    dialog.hwndOwner = window;
    dialog.lpstrFilter = L"English Practice license (*.lic)\0*.lic\0";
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
        licenseMessage = L"Activation complete. Choose a licensed language to continue.";
    } catch (const exception &e) {
        licenseMessage = wide(e.what());
    }
    sync();
}
