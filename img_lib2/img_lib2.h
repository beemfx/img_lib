

/* this ALWAYS GENERATED file contains the definitions for the interfaces */


 /* File created by MIDL compiler version 7.00.0555 */
/* at Sat Feb 18 18:37:21 2012
 */
/* Compiler settings for img_lib2.idl:
    Oicf, W1, Zp8, env=Win32 (32b run), target_arch=X86 7.00.0555 
    protocol : dce , ms_ext, c_ext
    error checks: allocation ref bounds_check enum stub_data 
    VC __declspec() decoration level: 
         __declspec(uuid()), __declspec(selectany), __declspec(novtable)
         DECLSPEC_UUID(), MIDL_INTERFACE()
*/
/* @@MIDL_FILE_HEADING(  ) */

#pragma warning( disable: 4049 )  /* more than 64k source lines */


/* verify that the <rpcndr.h> version is high enough to compile this file*/
#ifndef __REQUIRED_RPCNDR_H_VERSION__
#define __REQUIRED_RPCNDR_H_VERSION__ 440
#endif

#include "rpc.h"
#include "rpcndr.h"

#ifndef __RPCNDR_H_VERSION__
#error this stub requires an updated version of <rpcndr.h>
#endif // __RPCNDR_H_VERSION__

#ifndef COM_NO_WINDOWS_H
#include "windows.h"
#include "ole2.h"
#endif /*COM_NO_WINDOWS_H*/

#ifndef __img_lib2_h__
#define __img_lib2_h__

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

/* Forward Declarations */ 

#ifndef __IImg_FWD_DEFINED__
#define __IImg_FWD_DEFINED__
typedef interface IImg IImg;
#endif 	/* __IImg_FWD_DEFINED__ */


#ifndef __Img_FWD_DEFINED__
#define __Img_FWD_DEFINED__

#ifdef __cplusplus
typedef class Img Img;
#else
typedef struct Img Img;
#endif /* __cplusplus */

#endif 	/* __Img_FWD_DEFINED__ */


/* header files for imported files */
#include "oaidl.h"
#include "ocidl.h"
#include "img_lib_types.h"

#ifdef __cplusplus
extern "C"{
#endif 


#ifndef __IImg_INTERFACE_DEFINED__
#define __IImg_INTERFACE_DEFINED__

/* interface IImg */
/* [unique][helpstring][uuid][object] */ 


EXTERN_C const IID IID_IImg;

#if defined(__cplusplus) && !defined(CINTERFACE)
    
    MIDL_INTERFACE("E75CF1B4-E222-438C-8DE5-7C1006F25864")
    IImg : public IUnknown
    {
    public:
        virtual /* [helpstring] */ HRESULT STDMETHODCALLTYPE Open( 
            /* [in] */ img_byte *pData,
            /* [in] */ img_dword nSize) = 0;
        
        virtual /* [helpstring] */ HRESULT STDMETHODCALLTYPE Close( void) = 0;
        
        virtual /* [helpstring] */ HRESULT STDMETHODCALLTYPE GetDesc( 
            /* [out] */ IMG_DESC *pDesc) = 0;
        
        virtual /* [helpstring] */ HRESULT STDMETHODCALLTYPE CopyBits( 
            /* [out] */ IMG_DEST_RECT *pDest,
            /* [in] */ IMGFILTER Filter,
            /* [in] */ IMG_RECT *pSrc,
            /* [in] */ img_byte nExtra) = 0;
        
        virtual /* [helpstring] */ HRESULT STDMETHODCALLTYPE GetPalette( 
            /* [out] */ img_byte *pPalette) = 0;
        
        virtual /* [helpstring] */ HRESULT STDMETHODCALLTYPE OpenA( 
            /* [in] */ img_char *szFilename) = 0;
        
        virtual /* [helpstring] */ HRESULT STDMETHODCALLTYPE OpenW( 
            /* [in] */ img_wchar *szFilename) = 0;
        
        virtual /* [helpstring] */ HRESULT STDMETHODCALLTYPE IsOpen( 
            /* [out] */ img_bool *bOpen) = 0;
        
    };
    
#else 	/* C style interface */

    typedef struct IImgVtbl
    {
        BEGIN_INTERFACE
        
        HRESULT ( STDMETHODCALLTYPE *QueryInterface )( 
            IImg * This,
            /* [in] */ REFIID riid,
            /* [annotation][iid_is][out] */ 
            __RPC__deref_out  void **ppvObject);
        
        ULONG ( STDMETHODCALLTYPE *AddRef )( 
            IImg * This);
        
        ULONG ( STDMETHODCALLTYPE *Release )( 
            IImg * This);
        
        /* [helpstring] */ HRESULT ( STDMETHODCALLTYPE *Open )( 
            IImg * This,
            /* [in] */ img_byte *pData,
            /* [in] */ img_dword nSize);
        
        /* [helpstring] */ HRESULT ( STDMETHODCALLTYPE *Close )( 
            IImg * This);
        
        /* [helpstring] */ HRESULT ( STDMETHODCALLTYPE *GetDesc )( 
            IImg * This,
            /* [out] */ IMG_DESC *pDesc);
        
        /* [helpstring] */ HRESULT ( STDMETHODCALLTYPE *CopyBits )( 
            IImg * This,
            /* [out] */ IMG_DEST_RECT *pDest,
            /* [in] */ IMGFILTER Filter,
            /* [in] */ IMG_RECT *pSrc,
            /* [in] */ img_byte nExtra);
        
        /* [helpstring] */ HRESULT ( STDMETHODCALLTYPE *GetPalette )( 
            IImg * This,
            /* [out] */ img_byte *pPalette);
        
        /* [helpstring] */ HRESULT ( STDMETHODCALLTYPE *OpenA )( 
            IImg * This,
            /* [in] */ img_char *szFilename);
        
        /* [helpstring] */ HRESULT ( STDMETHODCALLTYPE *OpenW )( 
            IImg * This,
            /* [in] */ img_wchar *szFilename);
        
        /* [helpstring] */ HRESULT ( STDMETHODCALLTYPE *IsOpen )( 
            IImg * This,
            /* [out] */ img_bool *bOpen);
        
        END_INTERFACE
    } IImgVtbl;

    interface IImg
    {
        CONST_VTBL struct IImgVtbl *lpVtbl;
    };

    

#ifdef COBJMACROS


#define IImg_QueryInterface(This,riid,ppvObject)	\
    ( (This)->lpVtbl -> QueryInterface(This,riid,ppvObject) ) 

#define IImg_AddRef(This)	\
    ( (This)->lpVtbl -> AddRef(This) ) 

#define IImg_Release(This)	\
    ( (This)->lpVtbl -> Release(This) ) 


#define IImg_Open(This,pData,nSize)	\
    ( (This)->lpVtbl -> Open(This,pData,nSize) ) 

#define IImg_Close(This)	\
    ( (This)->lpVtbl -> Close(This) ) 

#define IImg_GetDesc(This,pDesc)	\
    ( (This)->lpVtbl -> GetDesc(This,pDesc) ) 

#define IImg_CopyBits(This,pDest,Filter,pSrc,nExtra)	\
    ( (This)->lpVtbl -> CopyBits(This,pDest,Filter,pSrc,nExtra) ) 

#define IImg_GetPalette(This,pPalette)	\
    ( (This)->lpVtbl -> GetPalette(This,pPalette) ) 

#define IImg_OpenA(This,szFilename)	\
    ( (This)->lpVtbl -> OpenA(This,szFilename) ) 

#define IImg_OpenW(This,szFilename)	\
    ( (This)->lpVtbl -> OpenW(This,szFilename) ) 

#define IImg_IsOpen(This,bOpen)	\
    ( (This)->lpVtbl -> IsOpen(This,bOpen) ) 

#endif /* COBJMACROS */


#endif 	/* C style interface */




#endif 	/* __IImg_INTERFACE_DEFINED__ */



#ifndef __img_lib2Lib_LIBRARY_DEFINED__
#define __img_lib2Lib_LIBRARY_DEFINED__

/* library img_lib2Lib */
/* [helpstring][version][uuid] */ 


EXTERN_C const IID LIBID_img_lib2Lib;

EXTERN_C const CLSID CLSID_Img;

#ifdef __cplusplus

class DECLSPEC_UUID("6D27093B-EABC-4E9B-A633-1611D80D8E7D")
Img;
#endif
#endif /* __img_lib2Lib_LIBRARY_DEFINED__ */

/* Additional Prototypes for ALL interfaces */

/* end of Additional Prototypes */

#ifdef __cplusplus
}
#endif

#endif


