// (c) Beem Media. All rights reserved.

#include "ImageLoader.h"

#include <exception>

namespace
{
	// Copies an image into a bitmap of the given size. Throws if there is not
	// enough memory.
	bool CopyToBitmap(IMG* image, int width, int height, IMGFILTER filter, Bitmap& out)
	{
		if (static_cast<uint64_t>(width) * height > SIZE_MAX / sizeof(uint32_t))
			return false;

		out.width = width;
		out.height = height;
		out.pixels.resize(static_cast<size_t>(width) * height);

		IMG_DEST_RECT dest = {};
		dest.nWidth = width;
		dest.nHeight = height;
		dest.nFormat = IMGFMT_A8R8G8B8;
		dest.nOrient = IMGORIENT_TOPLEFT;
		dest.rcCopy.right = width;
		dest.rcCopy.bottom = height;
		dest.pImage = out.pixels.data();
		return IMG_CopyBits(image, &dest, filter, nullptr, 0xFF) != IMG_FALSE;
	}

	std::shared_ptr<Image> OpenImage(const std::wstring& path)
	{
		try
		{
			auto image = std::make_shared<Image>();
			image->handle = IMG_OpenW(path.c_str());
			if (!image->handle || !IMG_GetDesc(image->handle, &image->desc))
				return nullptr;
			if (!CopyToBitmap(image->handle, image->desc.Width, image->desc.Height, IMGFILTER_POINT, image->full))
				return nullptr;
			return image;
		}
		catch (const std::exception&)
		{
			return nullptr;
		}
	}

	// Hands a result to the window, deleting it if that fails.
	template <typename T>
	void Post(HWND window, UINT message, std::unique_ptr<T> result)
	{
		if (PostMessageW(window, message, 0, reinterpret_cast<LPARAM>(result.get())))
			result.release();
	}
}

void ImageLoader::Start(HWND window)
{
	m_window = window;
	m_thread = std::thread(&ImageLoader::Run, this);
}

void ImageLoader::Stop()
{
	if (!m_thread.joinable())
		return;

	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_quit = true;
	}
	m_wake.notify_one();
	m_thread.join();
}

void ImageLoader::Load(unsigned id, const std::wstring& path)
{
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_load.reset(new LoadRequest{ id, path });
		m_scale.reset();
	}
	m_wake.notify_one();
}

void ImageLoader::Scale(unsigned id, std::shared_ptr<Image> image, int width, int height, IMGFILTER filter)
{
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_scale.reset(new ScaleRequest{ id, std::move(image), width, height, filter });
	}
	m_wake.notify_one();
}

void ImageLoader::Run()
{
	for (;;)
	{
		std::unique_ptr<LoadRequest> load;
		std::unique_ptr<ScaleRequest> scale;
		{
			std::unique_lock<std::mutex> lock(m_mutex);
			m_wake.wait(lock, [this] { return m_quit || m_load || m_scale; });
			if (m_quit)
				return;

			if (m_load)
				load = std::move(m_load);
			else
				scale = std::move(m_scale);
		}

		if (load)
		{
			auto result = std::make_unique<LoadResult>();
			result->id = load->id;
			result->image = OpenImage(load->path);
			Post(m_window, WM_LOADED, std::move(result));
		}
		else
		{
			auto result = std::make_unique<ScaleResult>();
			result->id = scale->id;
			try
			{
				auto bitmap = std::make_unique<Bitmap>();
				if (CopyToBitmap(scale->image->handle, scale->width, scale->height, scale->filter, *bitmap))
					result->bitmap = std::move(bitmap);
			}
			catch (const std::exception&)
			{
				// The window keeps showing its preview.
			}
			Post(m_window, WM_SCALED, std::move(result));
		}
	}
}
