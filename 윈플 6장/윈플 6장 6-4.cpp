#include <windows.h>
#include <tchar.h>
#include "resource.h" // 대화상자 및 컨트롤 ID 정의 파일
// 전역 변수
HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Windows Programming 6-4";
HWND hDlgModeless = NULL; // 모덜리스 대화상자 핸들 저장

// 그리드 보드판 상수 및 상태 변수
const int GRID_SIZE = 40;     // 그리드 행/열 개수
const int CELL_SIZE = 15;     // 한 칸의 픽셀 크기
COLORREF board[40][40];       // 보드판의 색상 데이터 저장 (그리드 상태)
COLORREF current_color = RGB(255, 0, 0); // 현재 선택된 색상 (기본값: Red)
BOOL is_draw_mode = FALSE;    // '그리기' 버튼이 눌렸는지 여부 
BOOL is_drawing = FALSE;      // 마우스가 클릭되어 드래그 중인지 여부

// 색상 테이블 (라디오 버튼 순서: Red, Green, Blue, Cyan, Yellow, Magenta) 
COLORREF color_table[6] = {
    RGB(255, 0, 0),   // Red
    RGB(0, 255, 0),   // Green
    RGB(0, 0, 255),   // Blue
    RGB(0, 255, 255), // Cyan
    RGB(255, 255, 0), // Yellow
    RGB(255, 0, 255)  // Magenta
};

// 함수 선언
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK ModelessDlgProc(HWND hDlg, UINT iMessage, WPARAM wParam, LPARAM lParam);
void ClearBoard();

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
    HWND hWnd;
    MSG Message;
    WNDCLASSEX WndClass;
    g_hInst = hInstance;

        // 보드판 색상 초기화 (초기 상태는 모두 흰색 바탕)
        ClearBoard();

    WndClass.cbSize = sizeof(WndClass);
    WndClass.style = CS_HREDRAW | CS_VREDRAW;
    WndClass.lpfnWndProc = (WNDPROC)WndProc;
    WndClass.cbClsExtra = 0;
    WndClass.cbWndExtra = 0;
    WndClass.hInstance = hInstance;
    WndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    WndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    // 메인 윈도우의 배경을 교재 그림처럼 회색(기본 윈도우 배경)으로 설정
    WndClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    WndClass.lpszMenuName = NULL;
    WndClass.lpszClassName = lpszClass;
    WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassEx(&WndClass);

    // 1280x960 크기로 창 생성
    hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, 1280, 960, NULL, (HMENU)NULL, hInstance, NULL);
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // 모덜리스 대화상자 생성 및 표시 
    // 메인 윈도우 우측에 배치하기 위해 위치 조정 가능
    hDlgModeless = CreateDialog(g_hInst, MAKEINTRESOURCE(IDD_DIALOG2), hWnd, (DLGPROC)ModelessDlgProc);
        if (hDlgModeless != NULL) {
            // 메인 윈도우 오른쪽에 붙여서 띄우기 위해 위치 지정 (예: x=650, y=50)
            SetWindowPos(hDlgModeless, HWND_TOP, 630, 50, 0, 0, SWP_NOSIZE);
                ShowWindow(hDlgModeless, SW_SHOW);
        }

    // 메시지 루프 (모덜리스 대화상자가 있으면 IsDialogMessage로 메시지를 먼저 가로채 처리해야 함)
    while (GetMessage(&Message, 0, 0, 0)) {
        if (hDlgModeless == NULL || !IsDialogMessage(hDlgModeless, &Message)) {
            TranslateMessage(&Message);
            DispatchMessage(&Message);
        }
    }
    return Message.wParam;
}

// 보드판을 흰색으로 모두 지우는 함수
void ClearBoard() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            board[i][j] = RGB(255, 255, 255); // White
        }
    }
}

// 메인 윈도우 프로시저 (좌측 그리드 보드판 및 마우스 드래그 처리) [cite: 1045]
LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    HDC hDC;

    switch (uMsg) {
    case WM_CREATE:
        break;

    case WM_PAINT: {
        hDC = BeginPaint(hWnd, &ps);

        // 40x40 그리드 보드판 그리기
        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                // 각 칸의 좌표 계산 (시작점 격자 여백 x=20, y=20 부여)
                int x1 = 20 + j * CELL_SIZE;
                int y1 = 20 + i * CELL_SIZE;
                int x2 = x1 + CELL_SIZE;
                int y2 = y1 + CELL_SIZE;

                // board 배열에 저장된 색상 브러시 생성하여 채우기 
                HBRUSH hBrush = CreateSolidBrush(board[i][j]);
                HBRUSH hOldBrush = (HBRUSH)SelectObject(hDC, hBrush);

                // 테두리가 있는 사각형 그리기 (그리드 선 생성 효과)
                Rectangle(hDC, x1, y1, x2, y2);

                SelectObject(hDC, hOldBrush);
                DeleteObject(hBrush);
            }
        }

        EndPaint(hWnd, &ps);
        break;
    }

    case WM_LBUTTONDOWN: {
        // 대화상자에서 '그리기' 모드가 활성화되어 있을 때만 작동 
        if (is_draw_mode) {
            is_drawing = TRUE;
            SetCapture(hWnd); // 마우스가 윈도우 밖으로 나가도 캡처 유지

            // 클릭된 좌표를 그리드 인덱스로 환산
            int mouseX = LOWORD(lParam);
            int mouseY = HIWORD(lParam);

            int j = (mouseX - 20) / CELL_SIZE;
            int i = (mouseY - 20) / CELL_SIZE;

            // 보드판 안 범위 체크
            if (i >= 0 && i < GRID_SIZE && j >= 0 && j < GRID_SIZE) {
                board[i][j] = current_color; // 현재 선택된 라디오 버튼 색상 적용 

                // 해당 칸 영역만 효율적으로 갱신 호출
                RECT r = { 20 + j * CELL_SIZE, 20 + i * CELL_SIZE, 20 + (j + 1) * CELL_SIZE, 20 + (i + 1) * CELL_SIZE };
                InvalidateRect(hWnd, &r, FALSE);
            }
        }
        break;
    }

    case WM_MOUSEMOVE: {
        // 마우스 왼쪽 버튼을 누른 채 드래그 중일 때 
        if (is_drawing && is_draw_mode) {
            int mouseX = LOWORD(lParam);
            int mouseY = HIWORD(lParam);

            int j = (mouseX - 20) / CELL_SIZE;
            int i = (mouseY - 20) / CELL_SIZE;

            if (i >= 0 && i < GRID_SIZE && j >= 0 && j < GRID_SIZE) {
                // 현재 드래그 중인 칸의 색상이 기존과 다를 때만 갱신 (화면 깜빡임 방지)
                if (board[i][j] != current_color) {
                    board[i][j] = current_color;
                        RECT r = { 20 + j * CELL_SIZE, 20 + i * CELL_SIZE, 20 + (j + 1) * CELL_SIZE, 20 + (i + 1) * CELL_SIZE };
                    InvalidateRect(hWnd, &r, FALSE);
                }
            }
        }
        break;
    }

    case WM_LBUTTONUP: {
        if (is_drawing) {
            is_drawing = FALSE;
            ReleaseCapture(); // 마우스 캡처 해제
        }
        break;
    }

    case WM_DESTROY:
        // 모덜리스 대화상자가 살아있다면 종료
        if (hDlgModeless != NULL) {
            DestroyWindow(hDlgModeless);
        }
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

// 우측 컨트롤 판넬 역할을 하는 모덜리스 대화상자 프로시저
BOOL CALLBACK ModelessDlgProc(HWND hDlg, UINT iMessage, WPARAM wParam, LPARAM lParam)
{
    // 부모 메인 윈도우 핸들 가져오기
    HWND hParentWnd = GetParent(hDlg);

    switch (iMessage) {
    case WM_INITDIALOG:
        // 최초 시작 시 첫 번째 라디오 버튼(Red)을 선택 상태로 설정
        // IDC_RADIO1부터 IDC_RADIO6까지 순서대로 배치되어 있어야 함
        CheckRadioButton(hDlg, IDC_RADIO1, IDC_RADIO6, IDC_RADIO1);
            current_color = color_table[0]; // Red 
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_BUTTON1: // 버튼 1: 그리기
            is_draw_mode = TRUE;
                MessageBox(hDlg, L"그리기 모드가 활성화되었습니다. 보드에 드래그하세요.", L"알림", MB_OK);
            break;

        case IDC_BUTTON2: // 버튼 2: 모두 지우기
            ClearBoard();
                is_draw_mode = FALSE; // 지우고 나면 오작동 방지를 위해 그리기 모드 해제(선택)
            InvalidateRect(hParentWnd, NULL, TRUE); // 부모 메인 윈도우 전체를 다시 그리도록 호출
            break;

        case IDC_BUTTON3: // 버튼 3: 종료하기
            DestroyWindow(hDlg);
                hDlgModeless = NULL;
                PostQuitMessage(0); // 앱 전체 종료
            break;

            // 라디오 버튼 6개 그룹에 대한 메시지 처리 (색상 변경) 
        case IDC_RADIO1: // Red
        case IDC_RADIO2: // Green
        case IDC_RADIO3: // Blue
        case IDC_RADIO4: // Cyan
        case IDC_RADIO5: // Yellow
        case IDC_RADIO6: // Magenta
        {
            int selectedID = LOWORD(wParam);
            // 라디오 버튼 그룹 체크 갱신 [cite: 627, 716]
            CheckRadioButton(hDlg, IDC_RADIO1, IDC_RADIO6, selectedID);

                // 클릭된 라디오 버튼의 인덱스(0~5) 계산 후 테이블 색상 적용 
                int index = selectedID - IDC_RADIO1;
            current_color = color_table[index];
                break;
        }
        }
        return TRUE;
    }
    return FALSE;
}