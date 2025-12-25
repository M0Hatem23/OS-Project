#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <thread>
#include <string>

#pragma comment(lib, "ws2_32.lib")

HWND hMessages, hInput, hSendButton;
SOCKET sock;
std::thread recvT;

void appendText(const std::wstring& text)
{
    int len = GetWindowTextLengthW(hMessages);
    SendMessageW(hMessages, EM_SETSEL, len, len);
    SendMessageW(hMessages, EM_REPLACESEL, FALSE, (LPARAM)text.c_str());
    SendMessageW(hMessages, EM_SCROLLCARET, 0, 0);
}

void receiveThread(SOCKET s)
{
    char buffer[1024];
    while (true)
    {
        int bytes = recv(s, buffer, sizeof(buffer) - 1, 0);
        if (bytes > 0)
        {
            buffer[bytes] = '\0';
            std::wstring msg(buffer, buffer + bytes);
            appendText(L"[Other] " + msg + L"\r\n");
        }
        else break;
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
        hMessages = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
            10, 10, 380, 300, hwnd, NULL, NULL, NULL);
        hInput = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            10, 320, 280, 25, hwnd, NULL, NULL, NULL);
        hSendButton = CreateWindowW(L"BUTTON", L"Send", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            300, 320, 90, 25, hwnd, (HMENU)1, NULL, NULL);
        break;

    case WM_COMMAND:
        if (LOWORD(wParam) == 1)
        {
            wchar_t buffer[512];
            GetWindowTextW(hInput, buffer, sizeof(buffer)/sizeof(wchar_t));
            std::wstring msg = buffer;
            if (!msg.empty())
            {
                std::string msgA(msg.begin(), msg.end());
                send(sock, msgA.c_str(), (int)msgA.size(), 0);
                appendText(L"[Me] " + msg + L"\r\n");
                SetWindowTextW(hInput, L"");
            }
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int wmain()
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;

    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) return 1;

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(sock, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) return 1;

    recvT = std::thread(receiveThread, sock);
    recvT.detach();

    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"ChatWindow";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(L"ChatWindow", L"Chat Client", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 410, 400,
        NULL, NULL, wc.hInstance, NULL);

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    shutdown(sock, SD_BOTH);
    closesocket(sock);
    WSACleanup();
    return 0;
}
