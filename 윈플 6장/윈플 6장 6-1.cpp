#include <windows.h>
#include <tchar.h>
#include <vector>
#include <cmath>
#include "resource.h"

HINSTANCE g_hInst;

LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Windows Programming 6-1";

LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK Dlalog_Proc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
    HWND hWnd;
    MSG Message;
    WNDCLASSEX WndClass;
    g_hInst = hInstance;
    WndClass.cbSize = sizeof(WndClass);
    WndClass.style = CS_HREDRAW | CS_VREDRAW;
    WndClass.lpfnWndProc = (WNDPROC)WndProc;
    WndClass.cbClsExtra = 0;
    WndClass.cbWndExtra = 0;
    WndClass.hInstance = hInstance;
    WndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    WndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    WndClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    WndClass.lpszMenuName = NULL;
    WndClass.lpszClassName = lpszClass;
    WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassEx(&WndClass);

    hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, 1280, 960, NULL, (HMENU)NULL, hInstance, NULL);
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    while (GetMessage(&Message, 0, 0, 0)) {
        TranslateMessage(&Message);
        DispatchMessage(&Message);
    }
    return Message.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg) {
    case WM_LBUTTONDOWN:
        DialogBox(g_hInst, MAKEINTRESOURCE(IDD_DIALOG1), hWnd, (DLGPROC)Dlalog_Proc);
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

//--- 실습 6-1 고무줄 효과 직선 이동 구현부 ---

// 애니메이션 시 실제로 밟고 갈 잘게 쪼갠 직선 경로 좌표들
std::vector<POINT> g_animRoute;

BOOL CALLBACK Dlalog_Proc(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    static int  shape = 0;       // 0: Rectangle, 1: Circle
    static int  sizeMode = 0;    // 0: Small, 1: Medium, 2: Large
    static BOOL isGridOn = TRUE;

    static BOOL isDrawMode = FALSE;
    static BOOL isDragging = FALSE;
    static BOOL isMoving = FALSE;

    static int  curPathIndex = 0;
    static int  timerSpeed = 50;

    // 도형의 중심 및 고무줄 직선 좌표 관리
    static POINT shapePos = { 200, 200 };
    static POINT ptStart = { 0, 0 };      // 직선 시작점
    static POINT ptDrag = { 0, 0 };      // 드래그 중인 실시간 마우스 점 (고무줄 끝점)
    static BOOL  hasLine = FALSE;         // 확정된 직선이 존재하는지 여부

    HDC hDC;
    PAINTSTRUCT ps;

    switch (iMsg) {
    case WM_INITDIALOG:
        CheckRadioButton(hDlg, IDC_RADIO1, IDC_RADIO3, IDC_RADIO1);
        CheckRadioButton(hDlg, IDC_RADIO4, IDC_RADIO6, IDC_RADIO4);
        CheckRadioButton(hDlg, IDC_RADIO7, IDC_RADIO8, IDC_RADIO7);

        CheckDlgButton(hDlg, IDC_CHECK1, BST_CHECKED);
        CheckDlgButton(hDlg, IDC_CHECK2, BST_CHECKED);
        CheckDlgButton(hDlg, IDC_CHECK3, BST_CHECKED);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_RADIO1: shape = 0; InvalidateRect(hDlg, NULL, TRUE); break;
        case IDC_RADIO3: shape = 1; InvalidateRect(hDlg, NULL, TRUE); break;

        case IDC_RADIO4: sizeMode = 0; InvalidateRect(hDlg, NULL, TRUE); break;
        case IDC_RADIO5: sizeMode = 1; InvalidateRect(hDlg, NULL, TRUE); break;
        case IDC_RADIO6: sizeMode = 2; InvalidateRect(hDlg, NULL, TRUE); break;

        case IDC_RADIO7: isGridOn = TRUE; InvalidateRect(hDlg, NULL, TRUE); break;
        case IDC_RADIO8: isGridOn = FALSE; InvalidateRect(hDlg, NULL, TRUE); break;

        case IDC_CHECK1:
        case IDC_CHECK2:
        case IDC_CHECK3:
            InvalidateRect(hDlg, NULL, TRUE);
            break;

            // Draw 버튼
        case IDC_BUTTON3:
            isDrawMode = TRUE;
            isMoving = FALSE;
            hasLine = FALSE;
            KillTimer(hDlg, 1);
            g_animRoute.clear();
            break;

            // Move 버튼
        case IDC_BUTTON4:
            if (!hasLine) {
                break;
            }
            isDrawMode = FALSE;
            isMoving = TRUE;
            curPathIndex = 0;
            SetTimer(hDlg, 1, timerSpeed, NULL);
            break;

            // Speed + 
        case IDC_BUTTON5:
            timerSpeed = max(10, timerSpeed - 15);
            if (isMoving) {
                KillTimer(hDlg, 1);
                SetTimer(hDlg, 1, timerSpeed, NULL);
            }
            break;

            // Speed -
        case IDC_BUTTON6:
            timerSpeed = min(300, timerSpeed + 15);
            if (isMoving) {
                KillTimer(hDlg, 1);
                SetTimer(hDlg, 1, timerSpeed, NULL);
            }
            break;

            // Quit
        case IDC_BUTTON7:
            KillTimer(hDlg, 1);
            EndDialog(hDlg, 0);
            break;
        }
        break;

        // --- 고무줄 직선 그리기 마우스 제어 ---
    case WM_LBUTTONDOWN:
        if (isDrawMode) {
            short x = LOWORD(lParam);
            short y = HIWORD(lParam);

            // 도형 중심 판정
            int radius = (sizeMode == 0) ? 15 : (sizeMode == 1) ? 30 : 45;
            if (abs(x - shapePos.x) <= radius && abs(y - shapePos.y) <= radius) {
                isDragging = TRUE;
                ptStart = shapePos; // 시작점은 무조건 현재 도형의 정중앙
                ptDrag = { x, y };
                InvalidateRect(hDlg, NULL, TRUE);
            }
        }
        break;

    case WM_MOUSEMOVE:
        if (isDrawMode && isDragging) {
            ptDrag.x = (short)LOWORD(lParam);
            ptDrag.y = (short)HIWORD(lParam);

            // 고무줄처럼 늘어나는 선을 실시간으로 갱신해서 보여주기 위해 무효화
            InvalidateRect(hDlg, NULL, TRUE);
        }
        break;

    case WM_LBUTTONUP:
        if (isDragging) {
            isDragging = FALSE;
            isDrawMode = FALSE;
            hasLine = TRUE; // 직선 확정

            // 마우스를 뗀 최종 목적지 정보로 애니메이션 경로 점들 생성 (선형 보간)
            g_animRoute.clear();
            double dx = ptDrag.x - ptStart.x;
            double dy = ptDrag.y - ptStart.y;
            double distance = sqrt(dx * dx + dy * dy);

            // 약 5픽셀 단위로 이동 경로점 쪼개기
            int steps = max(10, (int)(distance / 5));
            for (int i = 0; i <= steps; ++i) {
                POINT routePt;
                routePt.x = ptStart.x + (long)(dx * i / steps);
                routePt.y = ptStart.y + (long)(dy * i / steps);
                g_animRoute.push_back(routePt);
            }

            InvalidateRect(hDlg, NULL, TRUE);
        }
        break;

        // --- 애니메이션 타이머 ---
    case WM_TIMER:
        if (wParam == 1 && isMoving) {
            if (curPathIndex < (int)g_animRoute.size()) {
                shapePos = g_animRoute[curPathIndex];
                curPathIndex++;
                InvalidateRect(hDlg, NULL, TRUE);
            }
            else {
                KillTimer(hDlg, 1);
                isMoving = FALSE;
            }
        }
        break;

        // --- 화면 그리기 처리 ---
    case WM_PAINT:
        hDC = BeginPaint(hDlg, &ps);

        // 1. 격자(Grid)
        if (isGridOn) {
            HPEN hGridPen = CreatePen(PS_DOT, 1, RGB(200, 200, 200));
            HPEN hOldPen = (HPEN)SelectObject(hDC, hGridPen);
            for (int i = 0; i < 600; i += 30) {
                MoveToEx(hDC, i, 0, NULL); LineTo(hDC, i, 400);
                MoveToEx(hDC, 0, i, NULL); LineTo(hDC, 600, i);
            }
            SelectObject(hDC, hOldPen);
            DeleteObject(hGridPen);
        }

        // 2. 고무줄 선 효과 및 확정된 직선 그리기
        if (isDragging || hasLine) {
            HPEN hPathPen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0)); // 가이드선은 빨간색
            HPEN hOldPen = (HPEN)SelectObject(hDC, hPathPen);

            MoveToEx(hDC, ptStart.x, ptStart.y, NULL);
            if (isDragging) {
                // 드래그 중일 때는 실시간 마우스 위치(고무줄)까지 그림
                LineTo(hDC, ptDrag.x, ptDrag.y);
            }
            else {
                // 드래그가 끝난 후에는 최종 확정된 끝점까지 선 유지
                LineTo(hDC, ptDrag.x, ptDrag.y);
            }

            SelectObject(hDC, hOldPen);
            DeleteObject(hPathPen);
        }

        // 3. 브러시 색상 세팅
        {
            int r = (IsDlgButtonChecked(hDlg, IDC_CHECK1) == BST_CHECKED) ? 255 : 0;
            int g = (IsDlgButtonChecked(hDlg, IDC_CHECK2) == BST_CHECKED) ? 255 : 0;
            int b = (IsDlgButtonChecked(hDlg, IDC_CHECK3) == BST_CHECKED) ? 255 : 0;

            HBRUSH hBrush = CreateSolidBrush(RGB(r, g, b));
            HBRUSH hOldBrush = (HBRUSH)SelectObject(hDC, hBrush);

            int radius = 15;
            if (sizeMode == 1) radius = 30;
            if (sizeMode == 2) radius = 45;

            // 4. 도형 그리기
            if (shape == 0) {
                Rectangle(hDC, shapePos.x - radius, shapePos.y - radius, shapePos.x + radius, shapePos.y + radius);
            }
            else if (shape == 1) {
                Ellipse(hDC, shapePos.x - radius, shapePos.y - radius, shapePos.x + radius, shapePos.y + radius);
            }

            SelectObject(hDC, hOldBrush);
            DeleteObject(hBrush);
        }

        EndPaint(hDlg, &ps);
        return TRUE;

    case WM_CLOSE:
        KillTimer(hDlg, 1);
        EndDialog(hDlg, 0);
        return TRUE;
    }
    return FALSE;
}