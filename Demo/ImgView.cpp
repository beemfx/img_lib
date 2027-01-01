// (c) Beem Media. All rights reserved.

#include "ImageLoader.h"
#include "ShellRegistration.h"

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <string>
#include <vector>

// In 3rdParty.lib. Nonzero if libjpeg-turbo was built with its SIMD code.
extern "C" int jpeg_built_with_simd(void);

// Use the current look of the common controls.
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace
{
	constexpr const wchar_t* APP_NAME = L"ImgView";
	constexpr const wchar_t* FRAME_CLASS = L"ImgViewFrame";
	constexpr const wchar_t* CANVAS_CLASS = L"ImgViewCanvas";
	constexpr const wchar_t* SETTINGS_KEY = L"Software\\Beem Software\\ImgView";
	constexpr const wchar_t* RECENT_VALUE = L"RecentFiles";
	constexpr int ICON_ID = 1; // As in ImgView.rc.
	constexpr int MAX_RECENT = 10;
	constexpr int BACKGROUND = 128; // The gray behind and around the image.

	enum Command : WORD
	{
		CMD_OPEN = 100,
		CMD_CLOSE,
		CMD_EXPLORER_MENUS,
		CMD_EXIT,
		// The views must stay together for the radio check.
		CMD_VIEW_IMAGE,
		CMD_VIEW_BLEND,
		CMD_VIEW_ALPHA,
		CMD_REPEATING,
		CMD_FIT,
		// And so must the filters.
		CMD_FILTER_LINEAR,
		CMD_FILTER_POINT,
		CMD_ABOUT,
		CMD_RECENT_FIRST = 200,
		CMD_RECENT_LAST = CMD_RECENT_FIRST + MAX_RECENT - 1,
	};

	struct Viewer
	{
		HWND frame = nullptr;
		HWND canvas = nullptr;
		HWND status = nullptr;
		HMENU recentMenu = nullptr;
		ImageLoader loader;

		std::shared_ptr<Image> image;
		std::wstring path; // The file shown or being loaded.
		bool loading = false;
		bool failed = false;
		unsigned loadId = 0;

		Command view = CMD_VIEW_BLEND;
		Command filter = CMD_FILTER_LINEAR;
		bool repeating = false;
		bool fit = false;

		// The linear filtered copy used when fitting shrinks the image.
		std::unique_ptr<Bitmap> scaled;
		unsigned scaleId = 0;
		SIZE scaleRequested = {};

		int scrollX = 0;
		int scrollY = 0;
		bool layingOut = false;

		std::vector<std::wstring> recent;
	};

	Viewer g_viewer;

	// The part of a path after the last separator.
	const wchar_t* FileName(const std::wstring& path)
	{
		const size_t slash = path.find_last_of(L"\\/");
		return path.c_str() + (slash == std::wstring::npos ? 0 : slash + 1);
	}

	static inline int Scaled(HWND window, int value)
	{
		return MulDiv(value, GetDpiForWindow(window), USER_DEFAULT_SCREEN_DPI);
	}

	void LoadRecent()
	{
		DWORD size = 0;
		if (RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, RECENT_VALUE, RRF_RT_REG_MULTI_SZ, nullptr, nullptr, &size) != ERROR_SUCCESS)
			return;

		std::vector<wchar_t> text(size / sizeof(wchar_t) + 2);
		if (RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, RECENT_VALUE, RRF_RT_REG_MULTI_SZ, nullptr, text.data(), &size) != ERROR_SUCCESS)
			return;

		for (const wchar_t* entry = text.data(); *entry && g_viewer.recent.size() < MAX_RECENT; entry += wcslen(entry) + 1)
			g_viewer.recent.push_back(entry);
	}

	void AddRecent(const std::wstring& path)
	{
		auto& recent = g_viewer.recent;
		recent.erase(std::remove_if(recent.begin(), recent.end(), [&](const std::wstring& entry) { return _wcsicmp(entry.c_str(), path.c_str()) == 0; }), recent.end());
		recent.insert(recent.begin(), path);
		if (recent.size() > MAX_RECENT)
			recent.resize(MAX_RECENT);

		std::wstring text;
		for (const std::wstring& entry : recent)
			text.append(entry).push_back(L'\0');
		text.push_back(L'\0');
		RegSetKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, RECENT_VALUE, REG_MULTI_SZ, text.data(), static_cast<DWORD>(text.size() * sizeof(wchar_t)));
	}

	void FillRecentMenu()
	{
		while (RemoveMenu(g_viewer.recentMenu, 0, MF_BYPOSITION))
		{
		}

		if (g_viewer.recent.empty())
			AppendMenuW(g_viewer.recentMenu, MF_STRING | MF_GRAYED, 0, L"(None)");

		for (size_t i = 0; i < g_viewer.recent.size(); i++)
		{
			// A single & would underline the next letter.
			std::wstring label;
			for (wchar_t c : g_viewer.recent[i])
				label.append(c == L'&' ? 2 : 1, c);
			if (i < 9)
				label = L"&" + std::to_wstring(i + 1) + L"  " + label;
			AppendMenuW(g_viewer.recentMenu, MF_STRING, CMD_RECENT_FIRST + i, label.c_str());
		}
	}

	HMENU CreateMainMenu()
	{
		g_viewer.recentMenu = CreatePopupMenu();

		HMENU file = CreatePopupMenu();
		AppendMenuW(file, MF_STRING, CMD_OPEN, L"&Open...\tCtrl+O");
		AppendMenuW(file, MF_POPUP, reinterpret_cast<UINT_PTR>(g_viewer.recentMenu), L"Recent &Files");
		AppendMenuW(file, MF_STRING, CMD_CLOSE, L"&Close\tCtrl+W");
		AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
		AppendMenuW(file, MF_STRING, CMD_EXPLORER_MENUS, L"Add to Explorer &Menus");
		AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
		AppendMenuW(file, MF_STRING, CMD_EXIT, L"E&xit");

		HMENU view = CreatePopupMenu();
		AppendMenuW(view, MF_STRING, CMD_VIEW_IMAGE, L"&Image\tCtrl+I");
		AppendMenuW(view, MF_STRING, CMD_VIEW_BLEND, L"Image with Al&pha\tCtrl+B");
		AppendMenuW(view, MF_STRING, CMD_VIEW_ALPHA, L"&Alpha Only\tCtrl+A");
		AppendMenuW(view, MF_SEPARATOR, 0, nullptr);
		AppendMenuW(view, MF_STRING, CMD_REPEATING, L"&Repeating\tCtrl+R");
		AppendMenuW(view, MF_STRING, CMD_FIT, L"&Fit to Window\tCtrl+F");
		AppendMenuW(view, MF_SEPARATOR, 0, nullptr);
		AppendMenuW(view, MF_STRING, CMD_FILTER_LINEAR, L"&Linear Filter");
		AppendMenuW(view, MF_STRING, CMD_FILTER_POINT, L"Poi&nt Filter");

		HMENU help = CreatePopupMenu();
		AppendMenuW(help, MF_STRING, CMD_ABOUT, L"&About ImgView...");

		HMENU menu = CreateMenu();
		AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"&File");
		AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(view), L"&View");
		AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"&Help");
		return menu;
	}

	HACCEL CreateShortcuts()
	{
		ACCEL keys[] = {
			{ FCONTROL | FVIRTKEY, 'O', CMD_OPEN },
			{ FCONTROL | FVIRTKEY, 'W', CMD_CLOSE },
			{ FCONTROL | FVIRTKEY, 'I', CMD_VIEW_IMAGE },
			{ FCONTROL | FVIRTKEY, 'B', CMD_VIEW_BLEND },
			{ FCONTROL | FVIRTKEY, 'A', CMD_VIEW_ALPHA },
			{ FCONTROL | FVIRTKEY, 'R', CMD_REPEATING },
			{ FCONTROL | FVIRTKEY, 'F', CMD_FIT },
		};
		return CreateAcceleratorTableW(keys, ARRAYSIZE(keys));
	}

	void UpdateMenu(HMENU menu)
	{
		CheckMenuRadioItem(menu, CMD_VIEW_IMAGE, CMD_VIEW_ALPHA, g_viewer.view, MF_BYCOMMAND);
		CheckMenuRadioItem(menu, CMD_FILTER_LINEAR, CMD_FILTER_POINT, g_viewer.filter, MF_BYCOMMAND);
		CheckMenuItem(menu, CMD_REPEATING, g_viewer.repeating ? MF_CHECKED : MF_UNCHECKED);
		CheckMenuItem(menu, CMD_FIT, g_viewer.fit ? MF_CHECKED : MF_UNCHECKED);
		// Repeating always shows the image at its own size.
		EnableMenuItem(menu, CMD_FIT, g_viewer.repeating ? MF_GRAYED : MF_ENABLED);
		EnableMenuItem(menu, CMD_CLOSE, g_viewer.path.empty() ? MF_GRAYED : MF_ENABLED);
		CheckMenuItem(menu, CMD_EXPLORER_MENUS, ShellRegistration::IsRegistered() ? MF_CHECKED : MF_UNCHECKED);
	}

	// The size the image is drawn at in a canvas of the given size.
	SIZE DisplaySize(const RECT& client)
	{
		if (!g_viewer.image)
			return { 0, 0 };

		const int width = g_viewer.image->full.width;
		const int height = g_viewer.image->full.height;
		if (!g_viewer.fit || g_viewer.repeating)
			return { width, height };

		const double zoom = std::min(static_cast<double>(client.right) / width, static_cast<double>(client.bottom) / height);
		return { std::max(1L, std::lround(width * zoom)), std::max(1L, std::lround(height * zoom)) };
	}

	std::wstring DescribeFormat(const IMG_DESC& desc)
	{
		const wchar_t* names[] = { L"", L"Palette", L"X1R5G5B5", L"R5G6B5", L"R8G8B8", L"A8R8G8B8", L"A8B8G8R8", L"B8G8R8" };
		std::wstring text = std::to_wstring(desc.BitsPerPixel) + L"-bit ";
		if (desc.Format < ARRAYSIZE(names))
			text += names[desc.Format];
		if (desc.Format == IMGFMT_PALETTE)
			text += L" (" + std::to_wstring(desc.NumPaletteEntries) + L" colors)";
		return text;
	}

	void UpdateStatus()
	{
		std::wstring state, size, format, zoom;
		if (g_viewer.loading)
			state = std::wstring(L"Loading ") + FileName(g_viewer.path) + L"...";
		else if (g_viewer.failed)
			state = std::wstring(L"Could not open ") + FileName(g_viewer.path);
		else
			state = L"Ready";

		if (g_viewer.image)
		{
			const IMG_DESC& desc = g_viewer.image->desc;
			size = std::to_wstring(desc.Width) + L" x " + std::to_wstring(desc.Height);
			format = DescribeFormat(desc);

			RECT client = {};
			GetClientRect(g_viewer.canvas, &client);
			zoom = std::to_wstring(std::lround(100.0 * DisplaySize(client).cx / desc.Width)) + L"%";
		}

		const std::wstring* parts[] = { &state, &size, &format, &zoom };
		for (int i = 0; i < ARRAYSIZE(parts); i++)
			SendMessageW(g_viewer.status, SB_SETTEXTW, i, reinterpret_cast<LPARAM>(parts[i]->c_str()));
	}

	// Asks for a filtered copy if fitting has shrunk the image.
	void RequestScale()
	{
		if (!g_viewer.image || !g_viewer.fit || g_viewer.repeating || g_viewer.filter != CMD_FILTER_LINEAR)
			return;

		RECT client = {};
		GetClientRect(g_viewer.canvas, &client);
		const SIZE size = DisplaySize(client);
		if (client.right <= 0 || client.bottom <= 0 || size.cx >= g_viewer.image->full.width)
			return;
		if (size.cx == g_viewer.scaleRequested.cx && size.cy == g_viewer.scaleRequested.cy)
			return;

		g_viewer.scaleRequested = size;
		g_viewer.loader.Scale(++g_viewer.scaleId, g_viewer.image, size.cx, size.cy, IMGFILTER_LINEAR);
	}

	// Sets up the scroll bars and redraws, after anything which changes what is
	// shown or how big the canvas is.
	void UpdateLayout()
	{
		// Showing or hiding a scroll bar sends WM_SIZE.
		if (g_viewer.layingOut)
			return;
		g_viewer.layingOut = true;

		RECT window = {};
		GetWindowRect(g_viewer.canvas, &window);
		const int fullWidth = window.right - window.left;
		const int fullHeight = window.bottom - window.top;

		bool horizontal = false;
		bool vertical = false;
		int viewWidth = fullWidth;
		int viewHeight = fullHeight;
		if (g_viewer.image && !g_viewer.fit && !g_viewer.repeating)
		{
			const UINT dpi = GetDpiForWindow(g_viewer.canvas);
			const int barWidth = GetSystemMetricsForDpi(SM_CXVSCROLL, dpi);
			const int barHeight = GetSystemMetricsForDpi(SM_CYHSCROLL, dpi);
			// One bar takes room away, which can make the other necessary.
			for (int pass = 0; pass < 2; pass++)
			{
				horizontal = g_viewer.image->full.width > viewWidth;
				viewHeight = fullHeight - (horizontal ? barHeight : 0);
				vertical = g_viewer.image->full.height > viewHeight;
				viewWidth = fullWidth - (vertical ? barWidth : 0);
			}
		}

		const auto setBar = [](int bar, bool shown, int total, int page, int& position)
		{
			position = shown ? std::clamp(position, 0, std::max(0, total - page)) : 0;
			SCROLLINFO info = { sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS };
			info.nMax = shown ? total - 1 : 0;
			info.nPage = shown ? page : 1;
			info.nPos = position;
			SetScrollInfo(g_viewer.canvas, bar, &info, TRUE);
			ShowScrollBar(g_viewer.canvas, bar, shown);
		};
		setBar(SB_HORZ, horizontal, horizontal ? g_viewer.image->full.width : 0, viewWidth, g_viewer.scrollX);
		setBar(SB_VERT, vertical, vertical ? g_viewer.image->full.height : 0, viewHeight, g_viewer.scrollY);

		g_viewer.layingOut = false;
		RequestScale();
		UpdateStatus();
		InvalidateRect(g_viewer.canvas, nullptr, FALSE);
	}

	void ScrollTo(int x, int y)
	{
		SCROLLINFO info = { sizeof(info), SIF_RANGE | SIF_PAGE };
		const auto limit = [&info](int bar, int position)
		{
			GetScrollInfo(g_viewer.canvas, bar, &info);
			return std::clamp(position, 0, std::max(0, info.nMax + 1 - static_cast<int>(info.nPage)));
		};

		x = limit(SB_HORZ, x);
		y = limit(SB_VERT, y);
		if (x == g_viewer.scrollX && y == g_viewer.scrollY)
			return;

		g_viewer.scrollX = x;
		g_viewer.scrollY = y;
		SetScrollPos(g_viewer.canvas, SB_HORZ, x, TRUE);
		SetScrollPos(g_viewer.canvas, SB_VERT, y, TRUE);
		InvalidateRect(g_viewer.canvas, nullptr, FALSE);
	}

	// Handles WM_HSCROLL and WM_VSCROLL.
	void OnScroll(int bar, int code)
	{
		SCROLLINFO info = { sizeof(info), SIF_ALL };
		GetScrollInfo(g_viewer.canvas, bar, &info);

		const int line = Scaled(g_viewer.canvas, 32);
		int position = info.nPos;
		switch (code)
		{
		case SB_LINEUP: position -= line; break;
		case SB_LINEDOWN: position += line; break;
		case SB_PAGEUP: position -= info.nPage; break;
		case SB_PAGEDOWN: position += info.nPage; break;
		case SB_THUMBTRACK: position = info.nTrackPos; break;
		case SB_TOP: position = info.nMin; break;
		case SB_BOTTOM: position = info.nMax; break;
		default: return;
		}

		ScrollTo(bar == SB_HORZ ? position : g_viewer.scrollX, bar == SB_VERT ? position : g_viewer.scrollY);
	}

	// How a pixel of the image looks in the current view.
	static inline uint32_t Compose(uint32_t pixel, Command view)
	{
		if (view == CMD_VIEW_IMAGE)
			return pixel;

		const uint32_t alpha = pixel >> 24;
		const uint32_t behind = BACKGROUND * (255 - alpha);
		if (view == CMD_VIEW_ALPHA)
		{
			const uint32_t gray = (255 * alpha + behind) / 255;
			return (gray << 16) | (gray << 8) | gray;
		}

		const uint32_t red = (((pixel >> 16) & 0xFF) * alpha + behind) / 255;
		const uint32_t green = (((pixel >> 8) & 0xFF) * alpha + behind) / 255;
		const uint32_t blue = ((pixel & 0xFF) * alpha + behind) / 255;
		return (red << 16) | (green << 8) | blue;
	}

	// Draws the part of the image inside area, over pixels of the area's size.
	void DrawImage(const RECT& client, const RECT& area, std::vector<uint32_t>& out)
	{
		const SIZE size = DisplaySize(client);
		const int areaWidth = area.right - area.left;

		// A filtered copy of the right size is drawn as it is. Until there is one,
		// the nearest pixels of the full image are.
		const Bitmap* source = &g_viewer.image->full;
		if (g_viewer.fit && !g_viewer.repeating && g_viewer.filter == CMD_FILTER_LINEAR && g_viewer.scaled && g_viewer.scaled->width == size.cx && g_viewer.scaled->height == size.cy)
			source = g_viewer.scaled.get();

		// Where the top left of the image is on the canvas.
		int left = 0, top = 0;
		if (!g_viewer.repeating)
		{
			left = size.cx < client.right ? (client.right - size.cx) / 2 : -g_viewer.scrollX;
			top = size.cy < client.bottom ? (client.bottom - size.cy) / 2 : -g_viewer.scrollY;
		}

		// The column of the source for each column of the area, or -1.
		std::vector<int> columns(areaWidth);
		for (int i = 0; i < areaWidth; i++)
		{
			int x = area.left + i - left;
			if (g_viewer.repeating)
				x %= size.cx;
			columns[i] = (x >= 0 && x < size.cx) ? static_cast<int>(static_cast<int64_t>(x) * source->width / size.cx) : -1;
		}

		for (int row = area.top; row < area.bottom; row++)
		{
			int y = row - top;
			if (g_viewer.repeating)
				y %= size.cy;
			if (y < 0 || y >= size.cy)
				continue;

			const int sourceRow = static_cast<int>(static_cast<int64_t>(y) * source->height / size.cy);
			const uint32_t* from = &source->pixels[static_cast<size_t>(sourceRow) * source->width];
			uint32_t* to = &out[static_cast<size_t>(row - area.top) * areaWidth];
			for (int i = 0; i < areaWidth; i++)
			{
				if (columns[i] >= 0)
					to[i] = Compose(from[columns[i]], g_viewer.view);
			}
		}
	}

	void Paint(HWND canvas)
	{
		PAINTSTRUCT paint = {};
		HDC dc = BeginPaint(canvas, &paint);

		RECT client = {};
		GetClientRect(canvas, &client);
		const RECT area = paint.rcPaint;
		const int width = area.right - area.left;
		const int height = area.bottom - area.top;
		if (width > 0 && height > 0)
		{
			const uint32_t gray = (BACKGROUND << 16) | (BACKGROUND << 8) | BACKGROUND;
			std::vector<uint32_t> pixels(static_cast<size_t>(width) * height, gray);
			if (g_viewer.image)
				DrawImage(client, area, pixels);

			BITMAPINFO info = {};
			info.bmiHeader.biSize = sizeof(info.bmiHeader);
			info.bmiHeader.biWidth = width;
			info.bmiHeader.biHeight = -height; // Top row first.
			info.bmiHeader.biPlanes = 1;
			info.bmiHeader.biBitCount = 32;
			info.bmiHeader.biCompression = BI_RGB;
			SetDIBitsToDevice(dc, area.left, area.top, width, height, 0, 0, 0, height, pixels.data(), &info, DIB_RGB_COLORS);
		}

		if (g_viewer.loading || g_viewer.failed)
		{
			const wchar_t* text = g_viewer.loading ? L"Loading..." : L"Could not open the image.";
			HGDIOBJ oldFont = SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
			SetBkMode(dc, TRANSPARENT);
			SetTextColor(dc, RGB(255, 255, 255));
			DrawTextW(dc, text, -1, &client, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
			SelectObject(dc, oldFont);
		}

		EndPaint(canvas, &paint);
	}

	// Forgets the image being shown or loaded.
	void Reset()
	{
		g_viewer.image.reset();
		g_viewer.scaled.reset();
		g_viewer.scaleRequested = {};
		g_viewer.scrollX = 0;
		g_viewer.scrollY = 0;
		g_viewer.loading = false;
		g_viewer.failed = false;
		g_viewer.path.clear();
		// Results still on their way are for something else.
		g_viewer.loadId++;
		g_viewer.scaleId++;
	}

	void UpdateTitle()
	{
		const std::wstring title = g_viewer.path.empty() ? APP_NAME : std::wstring(FileName(g_viewer.path)) + L" - " + APP_NAME;
		SetWindowTextW(g_viewer.frame, title.c_str());
	}

	void Open(const std::wstring& path)
	{
		// The recent list needs a path which works from anywhere.
		wchar_t full[MAX_PATH] = {};
		const DWORD length = GetFullPathNameW(path.c_str(), MAX_PATH, full, nullptr);

		Reset();
		g_viewer.path = (length > 0 && length < MAX_PATH) ? full : path;
		g_viewer.loading = true;
		g_viewer.loader.Load(g_viewer.loadId, g_viewer.path);
		UpdateTitle();
		UpdateLayout();
	}

	void OnLoaded(std::unique_ptr<LoadResult> result)
	{
		if (result->id != g_viewer.loadId)
			return;

		g_viewer.loading = false;
		g_viewer.image = result->image;
		g_viewer.failed = !g_viewer.image;
		if (g_viewer.image)
			AddRecent(g_viewer.path);
		UpdateLayout();
	}

	void OnScaled(std::unique_ptr<ScaleResult> result)
	{
		if (result->id != g_viewer.scaleId)
			return;

		g_viewer.scaled = std::move(result->bitmap);
		InvalidateRect(g_viewer.canvas, nullptr, FALSE);
	}

	void ShowOpenDialog()
	{
		std::wstring patterns;
		for (const wchar_t* extension : ShellRegistration::EXTENSIONS)
			patterns += std::wstring(patterns.empty() ? L"*" : L";*") + extension;

		// Pairs of names and patterns, each ending with a null.
		std::wstring filter = L"Images";
		filter.push_back(L'\0');
		filter += patterns;
		filter.push_back(L'\0');
		filter += L"All files";
		filter.push_back(L'\0');
		filter += L"*.*";
		filter.push_back(L'\0');

		wchar_t path[MAX_PATH] = {};
		OPENFILENAMEW dialog = { sizeof(dialog) };
		dialog.hwndOwner = g_viewer.frame;
		dialog.lpstrFilter = filter.c_str();
		dialog.lpstrFile = path;
		dialog.nMaxFile = MAX_PATH;
		dialog.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
		if (GetOpenFileNameW(&dialog))
			Open(path);
	}

	void ToggleExplorerMenus()
	{
		if (ShellRegistration::IsRegistered())
			ShellRegistration::Unregister();
		else if (!ShellRegistration::Register())
			MessageBoxW(g_viewer.frame, L"Could not add ImgView to Explorer.", APP_NAME, MB_ICONWARNING);
	}

	void ShowAbout()
	{
		std::wstring text = L"Version 2.2026.12\nA basic image viewer built on img_lib.\n(c) 2006-2026 Beem Media. All rights reserved.\n\n"
			L"Uses zlib, libpng, giflib and libjpeg-turbo.\n"
			L"This software is based in part on the work of the Independent JPEG Group.\n\n";
		text += jpeg_built_with_simd() ? L"JPEG decoding: SIMD" : L"JPEG decoding: no SIMD";
		TaskDialog(g_viewer.frame, GetModuleHandleW(nullptr), L"About ImgView", APP_NAME, text.c_str(), TDCBF_OK_BUTTON,
			MAKEINTRESOURCEW(ICON_ID), nullptr);
	}

	void OnCommand(int command)
	{
		if (command >= CMD_RECENT_FIRST && command <= CMD_RECENT_LAST)
		{
			const size_t index = command - CMD_RECENT_FIRST;
			if (index < g_viewer.recent.size())
				Open(std::wstring(g_viewer.recent[index])); // A copy, since opening reorders the list.
			return;
		}

		switch (command)
		{
		case CMD_OPEN:
			ShowOpenDialog();
			return;
		case CMD_CLOSE:
			Reset();
			UpdateTitle();
			break;
		case CMD_EXPLORER_MENUS:
			ToggleExplorerMenus();
			return;
		case CMD_EXIT:
			DestroyWindow(g_viewer.frame);
			return;
		case CMD_VIEW_IMAGE:
		case CMD_VIEW_BLEND:
		case CMD_VIEW_ALPHA:
			g_viewer.view = static_cast<Command>(command);
			break;
		case CMD_REPEATING:
			g_viewer.repeating = !g_viewer.repeating;
			break;
		case CMD_FIT:
			if (g_viewer.repeating)
				return;
			g_viewer.fit = !g_viewer.fit;
			break;
		case CMD_FILTER_LINEAR:
		case CMD_FILTER_POINT:
			g_viewer.filter = static_cast<Command>(command);
			break;
		case CMD_ABOUT:
			ShowAbout();
			return;
		default:
			return;
		}

		UpdateLayout();
	}

	// Places the status bar at the bottom and the canvas in the space above it.
	void ArrangeChildren()
	{
		SendMessageW(g_viewer.status, WM_SIZE, 0, 0);

		RECT client = {};
		GetClientRect(g_viewer.frame, &client);
		RECT status = {};
		GetWindowRect(g_viewer.status, &status);

		const int widths[] = { Scaled(g_viewer.frame, 110), Scaled(g_viewer.frame, 200), Scaled(g_viewer.frame, 60) };
		int edges[4] = {};
		edges[0] = std::max(0, static_cast<int>(client.right) - widths[0] - widths[1] - widths[2]);
		edges[1] = edges[0] + widths[0];
		edges[2] = edges[1] + widths[1];
		edges[3] = -1;
		SendMessageW(g_viewer.status, SB_SETPARTS, ARRAYSIZE(edges), reinterpret_cast<LPARAM>(edges));

		MoveWindow(g_viewer.canvas, 0, 0, client.right, std::max(0L, client.bottom - (status.bottom - status.top)), TRUE);
		UpdateLayout();
	}

	LRESULT CALLBACK CanvasProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
	{
		switch (message)
		{
		case WM_SIZE:
			if (g_viewer.canvas)
				UpdateLayout();
			return 0;
		case WM_ERASEBKGND:
			return 1; // Painting covers everything.
		case WM_PAINT:
			Paint(window);
			return 0;
		case WM_HSCROLL:
			OnScroll(SB_HORZ, LOWORD(wParam));
			return 0;
		case WM_VSCROLL:
			OnScroll(SB_VERT, LOWORD(wParam));
			return 0;
		case WM_LBUTTONDOWN:
			SetFocus(window);
			return 0;
		case WM_MOUSEWHEEL:
		case WM_MOUSEHWHEEL:
		{
			const int distance = MulDiv(GET_WHEEL_DELTA_WPARAM(wParam), Scaled(window, 96), WHEEL_DELTA);
			if (message == WM_MOUSEHWHEEL)
				ScrollTo(g_viewer.scrollX + distance, g_viewer.scrollY);
			else if (GET_KEYSTATE_WPARAM(wParam) & MK_SHIFT)
				ScrollTo(g_viewer.scrollX - distance, g_viewer.scrollY);
			else
				ScrollTo(g_viewer.scrollX, g_viewer.scrollY - distance);
			return 0;
		}
		case WM_KEYDOWN:
			switch (wParam)
			{
			case VK_LEFT: OnScroll(SB_HORZ, SB_LINEUP); break;
			case VK_RIGHT: OnScroll(SB_HORZ, SB_LINEDOWN); break;
			case VK_UP: OnScroll(SB_VERT, SB_LINEUP); break;
			case VK_DOWN: OnScroll(SB_VERT, SB_LINEDOWN); break;
			case VK_PRIOR: OnScroll(SB_VERT, SB_PAGEUP); break;
			case VK_NEXT: OnScroll(SB_VERT, SB_PAGEDOWN); break;
			case VK_HOME: ScrollTo(0, 0); break;
			case VK_END: ScrollTo(INT_MAX, INT_MAX); break;
			}
			return 0;
		}
		return DefWindowProcW(window, message, wParam, lParam);
	}

	LRESULT CALLBACK FrameProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
	{
		switch (message)
		{
		case WM_SIZE:
			if (g_viewer.status && wParam != SIZE_MINIMIZED)
				ArrangeChildren();
			return 0;
		case WM_SETFOCUS:
			SetFocus(g_viewer.canvas);
			return 0;
		case WM_COMMAND:
			OnCommand(LOWORD(wParam));
			return 0;
		case WM_INITMENUPOPUP:
			if (reinterpret_cast<HMENU>(wParam) == g_viewer.recentMenu)
				FillRecentMenu();
			else
				UpdateMenu(reinterpret_cast<HMENU>(wParam));
			return 0;
		case WM_DROPFILES:
		{
			// One image per window, so only the first file is opened.
			HDROP drop = reinterpret_cast<HDROP>(wParam);
			wchar_t path[MAX_PATH] = {};
			const UINT length = DragQueryFileW(drop, 0, path, MAX_PATH);
			DragFinish(drop);
			if (length)
			{
				SetForegroundWindow(window);
				Open(path);
			}
			return 0;
		}
		case WM_DPICHANGED:
		{
			const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
			SetWindowPos(window, nullptr, suggested->left, suggested->top, suggested->right - suggested->left, suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
			return 0;
		}
		case ImageLoader::WM_LOADED:
			OnLoaded(std::unique_ptr<LoadResult>(reinterpret_cast<LoadResult*>(lParam)));
			return 0;
		case ImageLoader::WM_SCALED:
			OnScaled(std::unique_ptr<ScaleResult>(reinterpret_cast<ScaleResult*>(lParam)));
			return 0;
		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;
		}
		return DefWindowProcW(window, message, wParam, lParam);
	}

	bool CreateWindows(HINSTANCE instance, int show)
	{
		WNDCLASSEXW frameClass = { sizeof(frameClass) };
		frameClass.lpfnWndProc = FrameProc;
		frameClass.hInstance = instance;
		frameClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(ICON_ID));
		frameClass.hIconSm = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(ICON_ID), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));
		frameClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		frameClass.lpszClassName = FRAME_CLASS;

		WNDCLASSEXW canvasClass = { sizeof(canvasClass) };
		canvasClass.style = CS_HREDRAW | CS_VREDRAW;
		canvasClass.lpfnWndProc = CanvasProc;
		canvasClass.hInstance = instance;
		canvasClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		canvasClass.lpszClassName = CANVAS_CLASS;

		if (!RegisterClassExW(&frameClass) || !RegisterClassExW(&canvasClass))
			return false;

		g_viewer.frame = CreateWindowExW(0, FRAME_CLASS, APP_NAME, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, nullptr, CreateMainMenu(), instance, nullptr);
		if (!g_viewer.frame)
			return false;

		g_viewer.canvas = CreateWindowExW(0, CANVAS_CLASS, nullptr, WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_viewer.frame, nullptr, instance, nullptr);
		g_viewer.status = CreateWindowExW(0, STATUSCLASSNAMEW, nullptr, WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, g_viewer.frame, nullptr, instance, nullptr);
		if (!g_viewer.canvas || !g_viewer.status)
			return false;

		SetWindowPos(g_viewer.frame, nullptr, 0, 0, Scaled(g_viewer.frame, 900), Scaled(g_viewer.frame, 700), SWP_NOMOVE | SWP_NOZORDER);
		DragAcceptFiles(g_viewer.frame, TRUE);
		ShowWindow(g_viewer.frame, show);
		ArrangeChildren();
		return true;
	}
}

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int show)
{
	// Without this Windows would stretch the image on a high DPI display.
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

	const INITCOMMONCONTROLSEX controls = { sizeof(controls), ICC_BAR_CLASSES };
	InitCommonControlsEx(&controls);

	LoadRecent();
	if (!CreateWindows(instance, show))
		return 1;

	g_viewer.loader.Start(g_viewer.frame);

	int count = 0;
	wchar_t** arguments = CommandLineToArgvW(GetCommandLineW(), &count);
	if (arguments && count > 1)
		Open(arguments[1]);
	LocalFree(arguments);

	HACCEL shortcuts = CreateShortcuts();
	MSG message = {};
	while (GetMessageW(&message, nullptr, 0, 0) > 0)
	{
		if (!TranslateAcceleratorW(g_viewer.frame, shortcuts, &message))
		{
			TranslateMessage(&message);
			DispatchMessageW(&message);
		}
	}
	DestroyAcceleratorTable(shortcuts);

	g_viewer.loader.Stop();
	return static_cast<int>(message.wParam);
}
