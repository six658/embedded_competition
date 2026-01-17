#include "newhall.h"

struct Lig_Tem_End my_end;

char start0[] = "start";

// 全局变量定义
HWND buttons[9];

// 按钮状态数组，0号为42，一号为1，其余为0
int button_state[10] = { 42, 1, 0, 0, 0, 0, 0, 0, 0, 0 };

HWND CreateMainWindow(HINSTANCE hInstance, const char* className, const char* windowTitle) {
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = className;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0,
        className,
        windowTitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        800, 600,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    return hwnd;
}
void CreateButtons(HWND hwnd, HINSTANCE hInstance) {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            int buttonIndex = i * 3 + j;
            char buttonText[2];
            wsprintf(buttonText, "%d", buttonIndex + 1);

            // 所有按钮都为自绘按钮
            DWORD style = WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW;

            buttons[buttonIndex] = CreateWindow(
                "BUTTON",
                buttonText,
                style,
                SQUARE_START_X + j * (BUTTON_SIZE + BUTTON_GAP),
                SQUARE_START_Y + i * (BUTTON_SIZE + BUTTON_GAP),
                BUTTON_SIZE,
                BUTTON_SIZE,
                hwnd,
                (HMENU)(BUTTON_START_ID + buttonIndex),
                hInstance,
                NULL
            );
        }
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        // 设置绘图颜色为黑色
        HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
        SelectObject(hdc, hPen);

        // 绘制外围方框
        Rectangle(hdc,
            SQUARE_START_X - BUTTON_GAP,
            SQUARE_START_Y - BUTTON_GAP,
            SQUARE_START_X + 3 * (BUTTON_SIZE + BUTTON_GAP),
            SQUARE_START_Y + 3 * (BUTTON_SIZE + BUTTON_GAP)
        );

        DeleteObject(hPen);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND:
    {
        int buttonId = LOWORD(wParam) - BUTTON_START_ID;
        if (buttonId >= 0 && buttonId < 9) {
            char message[132];
            int i = buttonId;
            wsprintf(message, "%s", my_end.tem_log[my_end.num[i + 1]]);
            MessageBox(hwnd, message, "按钮点击", MB_OK);

            //wsprintf(message, "%s", my_end.tem_log[my_end.num[i + 1]]);
            //MessageBox(hwnd, message, "按钮点击", MB_OK);
        }
        return 0;
    }

    case WM_DESTROY:
    {
        PostQuitMessage(0);
        return 0;
    }

    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT lpDrawItem = (LPDRAWITEMSTRUCT)lParam;
        if (lpDrawItem->CtlType == ODT_BUTTON) {
            int btnIdx = lpDrawItem->CtlID - BUTTON_START_ID;
            // 黑框
            HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
            HGDIOBJ oldPen = SelectObject(lpDrawItem->hDC, hPen);
            Rectangle(lpDrawItem->hDC,
                lpDrawItem->rcItem.left,
                lpDrawItem->rcItem.top,
                lpDrawItem->rcItem.right,
                lpDrawItem->rcItem.bottom);
            SelectObject(lpDrawItem->hDC, oldPen);
            DeleteObject(hPen);
            // 底色判断
            COLORREF bgColor;
            if (button_state[my_end.num[btnIdx + 1]] == 1) {
                bgColor = RGB(0, 255, 0); // 绿
            }
            else if (button_state[my_end.num[btnIdx + 1]] == 2) {
                bgColor = RGB(255, 255, 0); // 黄
            }
            else if (button_state[my_end.num[btnIdx + 1]] == 3) {
                bgColor = RGB(255, 0, 0); // 红
            }
            else {
                bgColor = RGB(255, 255, 255); // 白
            }
            HBRUSH hBrush = CreateSolidBrush(bgColor);
            RECT fillRect = lpDrawItem->rcItem;
            InflateRect(&fillRect, -2, -2);
            FillRect(lpDrawItem->hDC, &fillRect, hBrush);
            DeleteObject(hBrush);
            // 黑字
            SetBkMode(lpDrawItem->hDC, TRANSPARENT);
            SetTextColor(lpDrawItem->hDC, RGB(0, 0, 0));
            char text[8] = "";
            GetWindowTextA(lpDrawItem->hwndItem, text, sizeof(text));
            DrawTextA(lpDrawItem->hDC, text, -1, &lpDrawItem->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            return TRUE;
        }
        break;
    }
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// 线程入口函数
//void in_newhall() {
//    const wchar_t CLASS_NAME[] = L"Sample Window Class";
//
//    // 创建主窗口
//    HWND hwnd = CreateMainWindow(GetModuleHandle(NULL), CLASS_NAME, L"九宫格按钮示例");
//
//    if (hwnd == NULL) {
//        return;
//    }
//
//    // 创建按钮
//    CreateButtons(hwnd, GetModuleHandle(NULL));
//
//    ShowWindow(hwnd, SW_SHOW);
//    UpdateWindow(hwnd);
//
//    // 消息循环
//    MSG msg = {};
//    while (GetMessage(&msg, NULL, 0, 0)) {
//        TranslateMessage(&msg);
//        DispatchMessage(&msg);
//    }
//}
