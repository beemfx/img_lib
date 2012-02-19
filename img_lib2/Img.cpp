// Img.cpp : Implementation of CImg

#include "stdafx.h"
#include "Img.h"


// CImg


STDMETHODIMP CImg::Open(img_byte* pData, img_dword nSize)
{
	Close();
	m_hImg=IMG_OpenMemory((img_void*)pData, nSize);
	if(m_hImg)
	{
		m_bOpen=TRUE;
		return S_OK;
	}
	m_bOpen=FALSE;
	return E_FAIL;
}

STDMETHODIMP CImg::Close(void)
{
	if(!m_bOpen)
		return S_FALSE;
		
	if(IMG_Delete(m_hImg))
	{
		m_bOpen=FALSE;
		m_hImg=NULL;
		return S_OK;
	}
	else
	{
		m_bOpen=FALSE;
		m_hImg=NULL;
		return E_FAIL;
	}
}

STDMETHODIMP CImg::GetDesc(IMG_DESC* pDesc)
{
	if(!m_bOpen)
		return E_FAIL;
		
	if(IMG_GetDesc(m_hImg, pDesc))
		return S_OK;
	else
		return E_FAIL;
}

STDMETHODIMP CImg::CopyBits(IMG_DEST_RECT* pDest, IMGFILTER Filter, IMG_RECT* pSrc, img_byte nExtra)
{
	if(!m_bOpen)
		return E_FAIL;
	
	if(IMG_CopyBits(m_hImg, pDest, Filter, pSrc, nExtra))
		return S_OK;
	else
		return E_FAIL;
}

STDMETHODIMP CImg::GetPalette(img_byte* pPalette)
{
	if(!m_bOpen)
		return E_FAIL;
	
	if(IMG_GetPalette(m_hImg, (img_void*)pPalette))
		return S_OK;
	else
		return E_FAIL;
}

STDMETHODIMP CImg::OpenA(img_char* szFilename)
{
	Close();
	m_hImg=IMG_OpenA(szFilename);
	if(!m_hImg)
	{
		m_bOpen=FALSE;
		m_hImg=IMG_NULL;
		return E_FAIL;
	}
	m_bOpen=TRUE;
	return S_OK;
}

STDMETHODIMP CImg::OpenW(img_wchar* szFilename)
{
	Close();
	m_hImg=IMG_OpenW(szFilename);
	if(!m_hImg)
	{
		m_bOpen=FALSE;
		m_hImg=IMG_NULL;
		return E_FAIL;
	}
	m_bOpen=TRUE;
	return S_OK;
}

STDMETHODIMP CImg::IsOpen(img_bool* bOpen)
{
	if(bOpen)
	{
		*bOpen=m_bOpen;
		return S_OK;
	}
	return E_FAIL;
}
