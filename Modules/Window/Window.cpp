#include "Window.h"

#include "Core/Assert.h"

#include <Windows.h>

namespace KujataEngine {

// ウィンドウの種類をOSに登録するときの名前。
static const wchar_t* const kWindowClassName = L"KujataEngine2Window";

/// <summary>
/// OSがウィンドウにメッセージを届けるたびに呼ばれる。
/// </summary>
static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
	// 窓を作っている途中のメッセージでは、まだWindowが結び付いていない。
	Window* window = reinterpret_cast<Window*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
	if (window != nullptr && window->DispatchToMessageHandlers(hwnd, message, wparam, lparam)) {
		return 1;
	}

	// 描画できる領域の上だけ、カーソルを出さないと答える。TRUEを返さないと既定の矢印に戻される。
	if (message == WM_SETCURSOR && LOWORD(lparam) == HTCLIENT && window != nullptr && !window->IsCursorVisible()) {
		SetCursor(nullptr);
		return TRUE;
	}

	// 閉じる操作ではGpuが描いている窓を消さず、ループの終了だけを頼む。
	if (message == WM_CLOSE) {
		PostQuitMessage(0);
		return 0;
	}

	return DefWindowProc(hwnd, message, wparam, lparam);
}

Window::Window(const wchar_t* title, int clientWidth, int clientHeight) {
	KUJATA_ASSERT(title != nullptr);
	KUJATA_ASSERT(clientWidth > 0);
	KUJATA_ASSERT(clientHeight > 0);

	title_ = title;
	clientWidth_ = clientWidth;
	clientHeight_ = clientHeight;
}

std::vector<std::string> Window::GetProvidedServices() {
	return { kWindowServiceName };
}

void Window::Startup(ServiceRegistry& services, FrameLoop& frameLoop) {
	frameLoop_ = &frameLoop;

	HINSTANCE instance = GetModuleHandle(nullptr);

	WNDCLASS windowClass = {};
	windowClass.lpfnWndProc = WindowProc;
	windowClass.hInstance = instance;
	windowClass.lpszClassName = kWindowClassName;
	windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
	const ATOM registeredClass = RegisterClass(&windowClass);
	KUJATA_ASSERT(registeredClass != 0);

	// 指定の大きさはタイトルバーと枠を除いた領域なので、枠を含めた大きさに直す。
	const DWORD windowStyle = WS_OVERLAPPEDWINDOW;
	RECT windowRect = { 0, 0, clientWidth_, clientHeight_ };
	AdjustWindowRect(&windowRect, windowStyle, FALSE);

	HWND hwnd = CreateWindow(
		kWindowClassName,
		title_,
		windowStyle,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		windowRect.right - windowRect.left,
		windowRect.bottom - windowRect.top,
		nullptr,
		nullptr,
		instance,
		nullptr);

	KUJATA_ASSERT(hwnd != nullptr);

	handle_ = hwnd;

	// WindowProcからこのWindowを取り出せるように、窓に結び付ける。
	SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

	ShowWindow(hwnd, SW_SHOW);

	// 受け取る側がIWindow*に戻せるように、void*にする前にIWindow*へ変換する。
	services.Register(kWindowServiceName, static_cast<IWindow*>(this));

	frameLoop.Register(kBeginFrame, [this]() {
		ProcessMessages();
	});
}

void Window::Shutdown() {
	// Appは逆順に終了するので、この時点でGpuの片付けは終わっている。
	if (handle_ != nullptr) {
		DestroyWindow(static_cast<HWND>(handle_));
	}

	UnregisterClass(kWindowClassName, GetModuleHandle(nullptr));
	handle_ = nullptr;
}

void* Window::GetNativeHandle() {
	return handle_;
}

int Window::GetClientWidth() {
	return clientWidth_;
}

int Window::GetClientHeight() {
	return clientHeight_;
}

void Window::AddMessageHandler(std::function<bool(void* windowHandle, uint32_t message, uint64_t wparam, int64_t lparam)> handler) {
	messageHandlers_.push_back(handler);
}

void Window::SetCursorVisible(bool isVisible) {
	isCursorVisible_ = isVisible;

	// WM_SETCURSORはマウスが動くまで届かないので、今マウスが領域の上にいれば、すぐに切り替える。
	POINT cursor = {};
	RECT client = {};
	HWND hwnd = static_cast<HWND>(handle_);
	if (hwnd == nullptr || !GetCursorPos(&cursor) || !ScreenToClient(hwnd, &cursor) || !GetClientRect(hwnd, &client)) {
		return;
	}
	if (PtInRect(&client, cursor)) {
		SetCursor(isVisible ? LoadCursor(nullptr, IDC_ARROW) : nullptr);
	}
}

bool Window::SetCursorPosition(int x, int y) {
	// ほかのアプリを使っている間にカーソルを奪わないように、前面のときだけ動かす。
	HWND hwnd = static_cast<HWND>(handle_);
	if (hwnd == nullptr || GetForegroundWindow() != hwnd) {
		return false;
	}

	POINT position = {x, y};
	if (!ClientToScreen(hwnd, &position)) {
		return false;
	}
	return SetCursorPos(position.x, position.y) != FALSE;
}

void Window::Close() {
	// 閉じるボタンと同じ道を通して、終了の手順を1つにする。
	PostMessage(static_cast<HWND>(handle_), WM_CLOSE, 0, 0);
}

bool Window::DispatchToMessageHandlers(void* windowHandle, uint32_t message, uint64_t wparam, int64_t lparam) {
	for (const auto& handler : messageHandlers_) {
		if (handler(windowHandle, message, wparam, lparam)) {
			return true;
		}
	}
	return false;
}

void Window::ProcessMessages() {
	MSG message = {};
	while (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE)) {
		if (message.message == WM_QUIT) {
			frameLoop_->RequestQuit();
		}

		TranslateMessage(&message);
		DispatchMessage(&message);
	}
}

} // namespace KujataEngine
