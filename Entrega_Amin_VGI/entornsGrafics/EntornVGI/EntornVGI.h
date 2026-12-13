
// EntornVGI.h: archivo de encabezado principal para la aplicación EntornVGI
//
#pragma once

#ifndef __AFXWIN_H__
	#error "incluir 'pch.h' antes de incluir este archivo para PCH"
#endif

#include "resource.h"       // Símbolos principales


// CEntornVGIApp:
// Consulte EntornVGI.cpp para obtener información sobre la implementación de esta clase
//

class CEntornVGIApp : public CWinAppEx
{
public:
    int verificationExitCode = -1;
	CEntornVGIApp() noexcept;


// Reemplazos
public:
	virtual BOOL InitInstance();
	virtual int ExitInstance();
    BOOL LoadState(LPCTSTR section, CFrameImpl* frame) override;
    BOOL SaveState(LPCTSTR section, CFrameImpl* frame) override;

// Implementación
	UINT  m_nAppLook;
	BOOL  m_bHiColorIcons;

	virtual void PreLoadState();
	virtual void LoadCustomState();
	virtual void SaveCustomState();

	afx_msg void OnAppAbout();
    afx_msg void OnSingleFileNew();
    afx_msg void OnSingleFileOpen();
	DECLARE_MESSAGE_MAP()
private:
    HANDLE singleInstanceMutex = nullptr;
    bool oleInitialized = false;
    bool ActivateExistingDocument();
};

extern CEntornVGIApp theApp;
