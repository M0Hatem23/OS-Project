#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <string>
#include <mutex>
#include <atomic>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#define IDC_LOG 101
#define IDC_START 102

HWND hLog;
mutex mx;
atomic<bool> running(false);

void AppendLog(const string& text)
{
    lock_guard<mutex> lg(mx);
    int len = GetWindowTextLengthA(hLog);
    SendMessageA(hLog, EM_SETSEL, len, len);
    SendMessageA(hLog, EM_REPLACESEL, 0, (LPARAM)(text + "\r\n").c_str());
}

void relay(SOCKET from, SOCKET to)
{
    char buffer[1024];

    while (running)
    {
        int bytes = recv(from, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0)
        {
            AppendLog("Client disconnected");
            running = false;
            break;
        }

        buffer[bytes] = '\0';
        string msg(buffer);

        AppendLog("Received : " + msg);


        if (msg == "exit" || msg == "EXIT")
        {
            running = false;
            break;
        }

        send(to, buffer, bytes, 0);
    }
}

void ServerThread()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, 2);

    AppendLog("Server listening on port 8080...");

    SOCKET c1 = accept(server, nullptr, nullptr);
    AppendLog("Client 1 connected");

    SOCKET c2 = accept(server, nullptr, nullptr);
    AppendLog("Client 2 connected");

    thread t1(relay, c1, c2);
    thread t2(relay, c2, c1);

    t1.join();
    t2.join();

    closesocket(c1);
    closesocket(c2);
    closesocket(server);
    WSACleanup();

    AppendLog("Server stopped");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
        hLog = CreateWindowA(
            "EDIT", "",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL,
            10, 10, 460, 200,
            hwnd, (HMENU)IDC_LOG, nullptr, nullptr);

        CreateWindowA(
            "BUTTON", "Start Server",
            WS_CHILD | WS_VISIBLE,
            10, 220, 120, 30,
            hwnd, (HMENU)IDC_START, nullptr, nullptr);
        break;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDC_START && !running)
        {
            running = true;
            thread(ServerThread).detach();
        }
        break;

    case WM_DESTROY:
        running = false;
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow)
{
    WNDCLASSA wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = "SimpleServerGUI";

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "SimpleServerGUI", "TCP Relay Server",
        WS_OVERLAPPEDWINDOW,
        300, 200, 500, 320,
        nullptr, nullptr, hInst, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
