// ShellRegistration.h - Adds TexView3 to Explorer for the current user.
#pragma once

namespace ShellRegistration
{
	// True if the menu entries are present and point at this executable.
	bool IsRegistered();

	// Adds a right click "Open with TexView3" entry, and lists TexView3 under
	// "Open with", for each image type.  Returns false if a write failed.
	bool Register();

	// Removes everything Register added.
	void Unregister();
}
