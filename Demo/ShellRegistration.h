// (c) Beem Media. All rights reserved.

#pragma once

// Adds ImgView to Explorer for the current user.
namespace ShellRegistration
{
	// The types ImgView opens.
	constexpr const wchar_t* EXTENSIONS[] = { L".tga", L".bmp", L".dib", L".jpg", L".jpeg", L".png", L".gif" };

	// True if the menu entries are present and point at this executable.
	bool IsRegistered();

	// Adds a right click "Open with ImgView" entry, and lists ImgView under
	// "Open with", for each image type. Returns false if a write failed.
	bool Register();

	// Removes everything Register added.
	void Unregister();
}
