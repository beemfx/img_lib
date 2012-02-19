// Img.h : Declaration of the CImg

#pragma once
#include "resource.h"       // main symbols

#include "img_lib2.h"


#if defined(_WIN32_WCE) && !defined(_CE_DCOM) && !defined(_CE_ALLOW_SINGLE_THREADED_OBJECTS_IN_MTA)
#error "Single-threaded COM objects are not properly supported on Windows CE platform, such as the Windows Mobile platforms that do not include full DCOM support. Define _CE_ALLOW_SINGLE_THREADED_OBJECTS_IN_MTA to force ATL to support creating single-thread COM object's and allow use of it's single-threaded COM object implementations. The threading model in your rgs file was set to 'Free' as that is the only threading model supported in non DCOM Windows CE platforms."
#endif



// CImg

class ATL_NO_VTABLE CImg :
	public CComObjectRootEx<CComSingleThreadModel>,
	public CComCoClass<CImg, &CLSID_Img>,
	public IImg
{
public:
	CImg()
		: m_bOpen(FALSE)
	{
	}

DECLARE_REGISTRY_RESOURCEID(IDR_IMG1)


BEGIN_COM_MAP(CImg)
	COM_INTERFACE_ENTRY(IImg)
END_COM_MAP()



	DECLARE_PROTECT_FINAL_CONSTRUCT()

	HRESULT FinalConstruct()
	{
		return S_OK;
	}

	void FinalRelease()
	{
	}

public:

private:
	HIMG m_hImg;
	BOOL m_bOpen;
public:
	STDMETHOD(Open)(img_byte* pData, img_dword nSize);
	STDMETHOD(Close)(void);
	STDMETHOD(GetDesc)(IMG_DESC* pDesc);
	STDMETHOD(CopyBits)(IMG_DEST_RECT* pDest, IMGFILTER Filter, IMG_RECT* pSrc, img_byte nExtra);
	STDMETHOD(GetPalette)(img_byte* pPalette);
	STDMETHOD(OpenA)(img_char* szFilename);
	STDMETHOD(OpenW)(img_wchar* szFilename);
	STDMETHOD(IsOpen)(img_bool* bOpen);
};

OBJECT_ENTRY_AUTO(__uuidof(Img), CImg)
