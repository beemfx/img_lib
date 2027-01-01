// (c) Beem Media. All rights reserved.

#pragma once

#include "../img_lib/img_lib.h"

#include <windows.h>

#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// 32 bit pixels, 0xAARRGGBB, with the top row first.
struct Bitmap
{
	int width = 0;
	int height = 0;
	std::vector<uint32_t> pixels;
};

struct Image
{
	Image() = default;
	Image(const Image&) = delete;
	Image& operator=(const Image&) = delete;
	~Image() { IMG_Delete(handle); }

	IMG* handle = nullptr;
	IMG_DESC desc = {};
	Bitmap full; // The whole image at its own size.
};

// What the worker thread sends back. The window owns it once it has the message.
struct LoadResult
{
	unsigned id = 0;
	std::shared_ptr<Image> image; // Null if the file could not be opened.
};

struct ScaleResult
{
	unsigned id = 0;
	std::unique_ptr<Bitmap> bitmap; // Null if there was not enough memory.
};

// Opens and scales images on a thread of its own. Only the newest request of each
// kind is kept, so a request replaces one which has not been started.
class ImageLoader
{
public:
	// The messages posted to the window. lParam is a LoadResult* or ScaleResult*.
	static constexpr UINT WM_LOADED = WM_APP + 1;
	static constexpr UINT WM_SCALED = WM_APP + 2;

	ImageLoader() = default;
	ImageLoader(const ImageLoader&) = delete;
	ImageLoader& operator=(const ImageLoader&) = delete;
	~ImageLoader() { Stop(); }

	void Start(HWND window);
	// Waits for the request being worked on, and drops the others.
	void Stop();

	void Load(unsigned id, const std::wstring& path);
	void Scale(unsigned id, std::shared_ptr<Image> image, int width, int height, IMGFILTER filter);

private:
	struct LoadRequest
	{
		unsigned id = 0;
		std::wstring path;
	};

	struct ScaleRequest
	{
		unsigned id = 0;
		std::shared_ptr<Image> image;
		int width = 0;
		int height = 0;
		IMGFILTER filter = IMGFILTER_LINEAR;
	};

	void Run();

	HWND m_window = nullptr;
	std::thread m_thread;
	std::mutex m_mutex;
	std::condition_variable m_wake;
	std::unique_ptr<LoadRequest> m_load;
	std::unique_ptr<ScaleRequest> m_scale;
	bool m_quit = false;
};
