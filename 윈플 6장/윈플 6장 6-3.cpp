#include <windows.h>
#include <tchar.h>
#include <stdio.h>
#include <math.h>     // x^2(제곱) 계산용
#include "resource.h" // 계산기 리소스 ID가 정의된 헤더 

// 전역 변수
HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Calculator Class";
LPCTSTR lpszWindowName = L"Windows Programming 1 (실습 6-3 계산기)";
HWND hDlgCalc = NULL; // 모덜리스 대화상자 핸들 

// 계산기 내부 상태 관리 변수들 [cite: 1156, 1158]
TCHAR szDisplay[256] = L"0";  // 에디트 박스 표시 문자열 버퍼
TCHAR szSavedNum[256] = L"";  // 이전에 입력된 숫자 저장 버퍼
TCHAR chOp = 0;               // 활성화된 연산자 (+, -, *, /)
BOOL bNewNumber = TRUE;       // 새 숫자를 입력할 타이밍인지 여부
BOOL bIsBinaryMode = FALSE;   // 현재 이진수 출력 모드 여부 

// 함수 선언
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK CalcDlgProc(HWND hDlg, UINT iMessage, WPARAM wParam, LPARAM lParam);
void UpdateCalcDisplay(HWND hDlg);
void AppendDigit(TCHAR c);
void RunCalculation();
void ReverseString(TCHAR* str);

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
    WndClass.hbrBackground = (HBRUSH)GetStockObject(GRAY_BRUSH); // 계산기 배경 테두리 느낌의 회색
    WndClass.lpszMenuName = NULL;
    WndClass.lpszClassName = lpszClass;
    WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassEx(&WndClass);

    // 메인 부모 창 생성
    hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 100, 100, 450, 550, NULL, (HMENU)NULL, hInstance, NULL);
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // 모덜리스 대화상자로 구현된 계산기 판넬 띄우기 (리소스의 IDD_DIALOG3 매핑)
    hDlgCalc = CreateDialog(g_hInst, MAKEINTRESOURCE(IDD_DIALOG3), hWnd, (DLGPROC)CalcDlgProc);
    if (hDlgCalc != NULL) {
        // 부모 창 안쪽에 정렬 배치 
        SetWindowPos(hDlgCalc, HWND_TOP, 10, 10, 0, 0, SWP_NOSIZE);
        ShowWindow(hDlgCalc, SW_SHOW);
    }

    // 메시지 루프 (모덜리스 대화상자 전용 IsDialogMessage 연동)
    while (GetMessage(&Message, 0, 0, 0)) {
        if (hDlgCalc == NULL || !IsDialogMessage(hDlgCalc, &Message)) {
            TranslateMessage(&Message);
            DispatchMessage(&Message);
        }
    }
    return Message.wParam;
}

// 메인 부모 윈도우 프로시저
LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg) {
    case WM_DESTROY:
        if (hDlgCalc != NULL) {
            DestroyWindow(hDlgCalc); // 모덜리스 창 소멸 
        }
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

// 모덜리스 계산기 대화상자의 핵심 메시지 처리 핸들러
BOOL CALLBACK CalcDlgProc(HWND hDlg, UINT iMessage, WPARAM wParam, LPARAM lParam)
{
    switch (iMessage) {
    case WM_INITDIALOG:
        UpdateCalcDisplay(hDlg); // 시작 시 초기 문자 '0' 표시 
        return TRUE;

    case WM_COMMAND:
        WORD wControlID = LOWORD(wParam);

        // 1. 숫자 버튼 처리 (IDC_BUTTON_1 ~ IDC_BUTTON_10에 대응하는 0 ~ 9 처리)
        if (wControlID >= IDC_BUTTON_1 && wControlID <= IDC_BUTTON_10) {
            // [수정]: IDC_BUTTON1 대신 정확히 언더바가 포함된 IDC_BUTTON_1을 빼주어야 올바른 문자가 나옵니다.
            TCHAR cDigit = '0' + (wControlID - IDC_BUTTON_1);
            AppendDigit(cDigit);
            UpdateCalcDisplay(hDlg);
            return TRUE;
        }

        // 2. 기능성 연산 버튼 처리
        switch (wControlID) {
        case IDC_BUTTON_11:   // 사칙연산 기호 (+, -, *, /) [cite: 1138]
        case IDC_BUTTON_12:
        case IDC_BUTTON_13:
        case IDC_BUTTON_14: {
            RunCalculation(); // 기존에 대기 중이던 연산이 있다면 먼저 정산 [cite: 1159]
            _tcscpy_s(szSavedNum, szDisplay); // 현재 값을 이전 버퍼에 저장

            if (wControlID == IDC_BUTTON_11) chOp = '+';
            if (wControlID == IDC_BUTTON_12) chOp = '-';
            if (wControlID == IDC_BUTTON_13) chOp = '*';
            if (wControlID == IDC_BUTTON_14) chOp = '/';

            bNewNumber = TRUE; // 다음 숫자는 이어붙이지 않고 새로 씀
            break;
        }

        case IDC_BUTTON_15: // 대입 연산자 (=) [cite: 1139]
            RunCalculation();
            chOp = 0;
            bNewNumber = TRUE;
            UpdateCalcDisplay(hDlg);
            break;

        case IDC_BUTTON_16: // [버튼 1] R 버튼: 앞뒤 순서 뒤집기 [cite: 1143]
            ReverseString(szDisplay);
            UpdateCalcDisplay(hDlg);
            break;

        case IDC_BUTTON_17: // [버튼 2] CE 버튼: 마지막 입력값 클리어 [cite: 1145]
            _tcscpy_s(szDisplay, L"0");
            bNewNumber = TRUE;
            UpdateCalcDisplay(hDlg);
            break;

        case IDC_BUTTON_18: // [버튼 3] C 버튼: 마스터 전체 초기화 [cite: 1147]
            _tcscpy_s(szDisplay, L"0");
            _tcscpy_s(szSavedNum, L"");
            chOp = 0;
            bNewNumber = TRUE;
            bIsBinaryMode = FALSE;
            UpdateCalcDisplay(hDlg);
            break;

        case IDC_BUTTON_19: { // [버튼 4] 2진수 토글 버튼 
            bIsBinaryMode = !bIsBinaryMode;
            UpdateCalcDisplay(hDlg);
            break;
        }

        case IDC_BUTTON_20: { // [버튼 5] 1/2 절반 축소 버튼 [cite: 1149]
            double num = _tcstod(szDisplay, NULL);
            num /= 2.0;
            _stprintf_s(szDisplay, L"%g", num);
            UpdateCalcDisplay(hDlg);
            break;
        }

        case IDC_BUTTON_21: { // [버튼 6] *10 배수 버튼 [cite: 1150]
            double num = _tcstod(szDisplay, NULL);
            num *= 10.0;
            _stprintf_s(szDisplay, L"%g", num);
            UpdateCalcDisplay(hDlg);
            break;
        }

        case IDC_BUTTON_22: { // [버튼 7] Backspace 한 자리 지우기 버튼 [cite: 1151]
            size_t len = _tcslen(szDisplay);
            if (len > 1) {
                szDisplay[len - 1] = L'\0'; // 맨 끝 글자 제거 [cite: 1151]
            }
            else {
                _tcscpy_s(szDisplay, L"0"); // 한 자리 남았을 때 누르면 0으로 리셋 [cite: 1152]
            }
            UpdateCalcDisplay(hDlg);
            break;
        }

        case IDC_BUTTON_23: { // [버튼 8] x² 자승 계산 버튼 [cite: 1153]
            double num = _tcstod(szDisplay, NULL);
            num = pow(num, 2); // 제곱 연산 [cite: 1153]
            _stprintf_s(szDisplay, L"%g", num);
            UpdateCalcDisplay(hDlg);
            break;
        }

        case IDC_BUTTON_24: // [버튼 9] 종료하기 [cite: 1155]
            DestroyWindow(hDlg);
            hDlgCalc = NULL;
            PostQuitMessage(0);
            return TRUE;
        }
        return TRUE;
    }
    return FALSE;
}

// 화면 출력 갱신 보조 함수 (10진수 / 2진수 분기 포함)
void UpdateCalcDisplay(HWND hDlg)
{
    // [수정 중요]: 출력을 글자가 깨지는 버튼(IDC_BUTTON_19) 대신, 
    // 리소스에 있는 에디트 박스 ID인 'IDC_EDIT1'으로 명확하게 전송합니다!
    if (bIsBinaryMode) {
        int val = _ttoi(szDisplay);
        TCHAR szBin[128] = L"";
        TCHAR szTemp[128] = L"";

        if (val == 0) {
            _tcscpy_s(szBin, L"0");
        }
        else {
            while (val > 0) {
                _stprintf_s(szTemp, L"%d%s", val % 2, szBin);
                _tcscpy_s(szBin, szTemp);
                val /= 2;
            }
        }
        SetDlgItemText(hDlg, IDC_EDIT1, szBin);
    }
    else {
        SetDlgItemText(hDlg, IDC_EDIT1, szDisplay);
    }
}

// 화면 버퍼에 연속으로 숫자를 이어 붙이는 함수
void AppendDigit(TCHAR c)
{
    // [수정]: 첫 글자가 '0'이고 새로운 '0'이 입력될 때는 무시하도록 예외 수정
    if (bNewNumber) {
        szDisplay[0] = c;
        szDisplay[1] = L'\0';
        bNewNumber = FALSE;
    }
    else {
        if (_tcscmp(szDisplay, L"0") == 0) {
            if (c == '0') return; // 의미 없는 앞에 붙는 0 방지
            szDisplay[0] = c;
        }
        else {
            size_t len = _tcslen(szDisplay);
            if (len < 254) {
                szDisplay[len] = c;
                szDisplay[len + 1] = L'\0';
            }
        }
    }
}

// 사칙연산 기호가 눌렸거나 '='을 처리할 때 누적 연산을 수행하는 함수
void RunCalculation()
{
    if (chOp == 0 || _tcslen(szSavedNum) == 0) return;

    double num1 = _tcstod(szSavedNum, NULL); // 이전 정수/실수 값 
    double num2 = _tcstod(szDisplay, NULL);  // 현재 에디트 박스의 값
    double result = 0.0;

    switch (chOp) {
    case '+': result = num1 + num2; break;
    case '-': result = num1 - num2; break;
    case '*': result = num1 * num2; break;
    case '/':
        if (num2 != 0.0) result = num1 / num2; // 0 나누기 예방 조치
        break;
    }

    // 결과값을 문자열 버퍼로 복원 [cite: 1157]
    _stprintf_s(szDisplay, L"%g", result);
    _tcscpy_s(szSavedNum, L""); // 연산 완결 후 세이브 버퍼 초기화
}

// [R] 버튼을 위한 문자열 순서 반전 알고리즘 스왑 함수 [cite: 1143]
void ReverseString(TCHAR* str)
{
    size_t len = _tcslen(str);
    if (len <= 1) return;

    size_t start = 0;
    size_t end = len - 1;
    while (start < end) {
        TCHAR temp = str[start];
        str[start] = str[end];
        str[end] = temp;
        start++;
        end--;
    }
}