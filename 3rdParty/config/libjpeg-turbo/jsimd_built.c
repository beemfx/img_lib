// (c) Beem Media. All rights reserved.

#include <jconfig.h>

// Not part of libjpeg-turbo, which has no public way to ask this. It is built
// into 3rdParty.lib with the same settings, for ImgView's About box.
int jpeg_built_with_simd(void)
{
#ifdef WITH_SIMD
	return 1;
#else
	return 0;
#endif
}
