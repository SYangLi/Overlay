import re

with open('c:/Users/SYang/Projects/Overlay/src/SettingsWindow.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Add define for ID_CMB_TOOLBAR
content = re.sub(r'#define ID_BTN_APPLY \s* 1004', '#define ID_BTN_APPLY      1004\n#define ID_CMB_TOOLBAR    1005', content)

# Add control creation
create_controls = '''    m_hwndChkStartup = CreateWindowExW(0, L"BUTTON", L"Start with Windows", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                       20, y, 280, 20, hwnd, (HMENU)(UINT_PTR)ID_CHK_STARTUP, m_hInstance, nullptr);
    SendMessageW(m_hwndChkStartup, WM_SETFONT, (WPARAM)hFont, FALSE);
    y += 35;

    createLabel(L"Toolbar Position:", 20, y, 280, 20); y += 20;
    m_hwndCmbToolbar = CreateWindowExW(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                       20, y, 280, 150, hwnd, (HMENU)(UINT_PTR)ID_CMB_TOOLBAR, m_hInstance, nullptr);
    SendMessageW(m_hwndCmbToolbar, WM_SETFONT, (WPARAM)hFont, FALSE);
    SendMessageW(m_hwndCmbToolbar, CB_ADDSTRING, 0, (LPARAM)L"Left");
    SendMessageW(m_hwndCmbToolbar, CB_ADDSTRING, 0, (LPARAM)L"Right");
    SendMessageW(m_hwndCmbToolbar, CB_ADDSTRING, 0, (LPARAM)L"Top");
    SendMessageW(m_hwndCmbToolbar, CB_ADDSTRING, 0, (LPARAM)L"Bottom");
    SendMessageW(m_hwndCmbToolbar, CB_ADDSTRING, 0, (LPARAM)L"Hidden");
    y += 45;'''

content = re.sub(r'    m_hwndChkStartup = CreateWindowExW[\s\S]*?y \+= 35;', create_controls, content)

# Add load logic
load_logic = '''    SendMessageW(m_hwndChkStartup, BM_SETCHECK, cfg.startWithWindows ? BST_CHECKED : BST_UNCHECKED, 0);

    std::wstring tbPos(cfg.toolbarPosition.begin(), cfg.toolbarPosition.end());
    int sel = 0;
    if (tbPos == L"Right") sel = 1;
    else if (tbPos == L"Top") sel = 2;
    else if (tbPos == L"Bottom") sel = 3;
    else if (tbPos == L"Hidden") sel = 4;
    SendMessageW(m_hwndCmbToolbar, CB_SETCURSEL, sel, 0);'''

content = content.replace('    SendMessageW(m_hwndChkStartup, BM_SETCHECK, cfg.startWithWindows ? BST_CHECKED : BST_UNCHECKED, 0);', load_logic)

# Add save logic
save_logic = '''    bool startWithWindows = (SendMessageW(m_hwndChkStartup, BM_GETCHECK, 0, 0) == BST_CHECKED);

    int tbIdx = (int)SendMessageW(m_hwndCmbToolbar, CB_GETCURSEL, 0, 0);
    std::string tbPos = "Left";
    if (tbIdx == 1) tbPos = "Right";
    else if (tbIdx == 2) tbPos = "Top";
    else if (tbIdx == 3) tbPos = "Bottom";
    else if (tbIdx == 4) tbPos = "Hidden";

    auto app = App::Instance();
    auto& cfg = app->GetConfig();

    bool hotkeyChanged  = (cfg.GetData().hotkey != hk);
    bool visualsChanged = (cfg.GetData().themeColor != clr || cfg.GetData().opacity != op || cfg.GetData().toolbarPosition != tbPos);
    bool startupChanged = (cfg.GetData().startWithWindows != startWithWindows);

    cfg.GetData().hotkey     = hk;
    cfg.GetData().themeColor = clr;
    cfg.GetData().opacity    = op;
    cfg.GetData().startWithWindows = startWithWindows;
    cfg.GetData().toolbarPosition = tbPos;
    cfg.Save();'''

content = re.sub(r'    bool startWithWindows[\s\S]*?cfg\.Save\(\);', save_logic, content)

with open('c:/Users/SYang/Projects/Overlay/src/SettingsWindow.cpp', 'w', encoding='utf-8') as f:
    f.write(content)
