// (c) Beem Media. All rights reserved.

#include "img_private.h"
#include "img_config.h"

#if IMG_HAS_PNG

#include <png.h>
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>

typedef struct _png_io
{
	img_void* file;
	IMG_CALLBACKS* pCB;
}png_io, *png_io_ptr;

static void user_error_fn(png_structp png_ptr, png_const_charp error_msg)
{
	// This must not return, or libpng prints the error itself.
	png_longjmp(png_ptr, 1);
}
static void user_warning_fn(png_structp png_ptr, png_const_charp warning_msg)
{
	// We don't care...
}


static png_voidp user_malloc(png_structp png_ptr, png_alloc_size_t nSize)
{
	return img_malloc(nSize);
}
static void user_free(png_structp png_ptr, png_voidp pMemory)
{
	img_free(pMemory);
}

static void user_read_data(png_structp png_ptr, png_bytep data, png_size_t length)
{
	png_io_ptr pio=(png_io_ptr)png_get_io_ptr(png_ptr);
	if(!pio || pio->pCB->read((img_void*)data, 1, (img_uint)length, pio->file)!=(img_uint)length)
		png_error(png_ptr, "The file ends early.");
}


HIMG IMG_LoadPNGCallbacks(img_void* stream, IMG_CALLBACKS* lpCB)
{
	png_structp png_ptr=IMG_NULL;
	png_infop info_ptr=IMG_NULL;
	png_infop end_info=IMG_NULL;
	png_io io_ptr={IMG_NULL, IMG_NULL};
	
	img_dword i=0;
	img_byte signature[8];
	// The img_lib stuff:
	// Volatile, since it changes after setjmp and is used if longjmp is called.
	IMAGE_S* volatile pImage=IMG_NULL;
	png_uint_32 nWidth=0, nHeight=0;
	img_dword nBytesPerPixel=0;


	// Check the signature first, so libpng only sees PNG files.
	lpCB->seek(stream, 0, IMG_SEEK_SET);
	if(lpCB->read(signature, 1, sizeof(signature), stream)!=sizeof(signature) || png_sig_cmp(signature, 0, sizeof(signature)))
		return IMG_NULL;
	lpCB->seek(stream, 0, IMG_SEEK_SET);

	// Create the png_struct.
	png_ptr = png_create_read_struct_2(
		PNG_LIBPNG_VER_STRING, 
		IMG_NULL,// (png_voidp)user_error_ptr,
		user_error_fn, 
		user_warning_fn,
		IMG_NULL,
		user_malloc,
		user_free);
		
	if (!png_ptr)
		return IMG_NULL;
		
	info_ptr = png_create_info_struct(png_ptr);
	if (!info_ptr)
	{
		png_destroy_read_struct(
			&png_ptr,
			(png_infopp)NULL, 
			(png_infopp)NULL);

		return IMG_NULL;
	}
	// If the png reading functions fail at
	// some point we have this error catching.
	
	if(setjmp(png_jmpbuf(png_ptr)))
	{
		png_destroy_read_struct(
			&png_ptr,
			&info_ptr,
			&end_info);
		// If the image has been allocated, we'll free any memory.
		if(pImage)
		{
			IMG_SAFE_FREE(pImage->pImage);
			IMG_SAFE_FREE(pImage);
		}
		return IMG_NULL;	
	}
	
	
	io_ptr.file=stream;
	io_ptr.pCB=lpCB;
	// Set up the reading callbacks...
	png_set_read_fn(png_ptr, &io_ptr, user_read_data);
	// png_set_read_user_chunk_fn(png_ptr, &io_ptr, user_read_data);
	// png_set_sig_bytes(png_ptr, 0);
	
#ifdef PNG_SET_USER_LIMITS_SUPPORTED
	// Images are limited to 65535 pixels wide and tall.
	png_set_user_limits(png_ptr, 0xFFFF, 0xFFFF);
#endif

	// Start reading the image:
	// png_read_info(png_ptr, info_ptr);
	// We won't support 64 bit images and we'll reverse the color components.
	// We also make sure we don't get a paletted image, and that grayscale
	// is expanded to RGB since there is no gray pixel format.
	png_read_png(png_ptr, info_ptr, PNG_TRANSFORM_STRIP_16|PNG_TRANSFORM_BGR|PNG_TRANSFORM_EXPAND|PNG_TRANSFORM_GRAY_TO_RGB, IMG_NULL);
	
	
	
	// Check that the image fits, and that its size fits in 32 bits.
	nWidth=png_get_image_width(png_ptr, info_ptr);
	nHeight=png_get_image_height(png_ptr, info_ptr);
	nBytesPerPixel=png_get_channels(png_ptr, info_ptr);
	if(nWidth>0xFFFF || nHeight>0xFFFF ||
		(img_dword)nWidth*nHeight>0xFFFFFFFFUL/nBytesPerPixel)
		longjmp(png_jmpbuf(png_ptr), 1);

	// Allocate memory for the image:
	pImage=(IMAGE_S*)img_malloc(sizeof(IMAGE_S));
	if(!pImage)
		longjmp(png_jmpbuf(png_ptr), 1);
	memset(pImage, 0, sizeof(IMAGE_S));	
	pImage->nWidth=(img_word)nWidth;
	pImage->nHeight=(img_word)nHeight;
	pImage->nBitDepth=(img_byte)png_get_bit_depth(png_ptr, info_ptr)*png_get_channels(png_ptr, info_ptr);
	pImage->nDataFmt=pImage->nBitDepth==32?IMGFMT_A8R8G8B8:IMGFMT_R8G8B8;
	pImage->nDataSize=(img_dword)nWidth*nHeight*nBytesPerPixel;
	pImage->nOrient=IMGORIENT_TOPLEFT;
	pImage->pImage=img_malloc(pImage->nDataSize);
	if(!pImage->pImage)
		longjmp(png_jmpbuf(png_ptr), 1);
	
	{
	png_bytepp row_pointers=png_get_rows(png_ptr, info_ptr);
	img_dword row_length=(img_dword)nWidth*nBytesPerPixel;
	for(i=0; i<pImage->nHeight; i++)
	{
		memcpy((img_byte*)pImage->pImage+i*row_length, row_pointers[i], row_length);
	}
	
	}
	
	png_destroy_read_struct(
		&png_ptr,
		&info_ptr,
		&end_info);
	return pImage;	
}

#endif // IMG_HAS_PNG
