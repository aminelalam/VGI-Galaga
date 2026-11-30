
// EntornVGI.cpp: define los comportamientos de las clases para la aplicación.
//

#include "pch.h"
#include "framework.h"
#include "afxwinappex.h"
#include "afxdialogex.h"
#include "EntornVGI.h"
#include "MainFrm.h"

#include "ChildFrm.h"
#include <fstream>
#include "EntornVGIDoc.h"
#include "EntornVGIView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CEntornVGIApp

BEGIN_MESSAGE_MAP(CEntornVGIApp, CWinAppEx)
	ON_COMMAND(ID_APP_ABOUT, &CEntornVGIApp::OnAppAbout)
	// Comandos de documento estándar basados en archivo
	ON_COMMAND(ID_FILE_NEW, &CEntornVGIApp::OnSingleFileNew)
	ON_COMMAND(ID_FILE_OPEN, &CEntornVGIApp::OnSingleFileOpen)
	// Comando de configuración de impresión estándar
	ON_COMMAND(ID_FILE_PRINT_SETUP, &CWinAppEx::OnFilePrintSetup)
END_MESSAGE_MAP()


// Construcción de CEntornVGIApp

CEntornVGIApp::CEntornVGIApp() noexcept
{
	m_bHiColorIcons = TRUE;


	m_nAppLook = 0;
	// admite Administrador de reinicio
	m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_ALL_ASPECTS;
#ifdef _MANAGED
	// Si la aplicación se compila para ser compatible con Common Language Runtime (/clr):
	//     1) Esta configuración adicional es necesaria para que la compatibilidad con el Administrador de reinicio funcione correctamente.
	//     2) En el proyecto, debe agregar una referencia a System.Windows.Forms para poder compilarlo.
	System::Windows::Forms::Application::SetUnhandledExceptionMode(System::Windows::Forms::UnhandledExceptionMode::ThrowException);
#endif

	// TODO: reemplace la cadena de identificador de aplicación siguiente por una cadena de identificador único; el formato
	// recomendado para la cadena es NombreCompañía.NombreProducto.Subproducto.InformaciónDeVersión
	SetAppID(_T("EntornVGI.AppID.NoVersion"));

	// TODO: agregar aquí el código de construcción,
	// Colocar toda la inicialización importante en InitInstance
}

// Único objeto CEntornVGIApp

CEntornVGIApp theApp;


// Inicialización de CEntornVGIApp

BOOL CEntornVGIApp::InitInstance()
{
    const bool verifyRendering = CString(GetCommandLineW()).Find(L"/verify-render") >= 0;
    if (!verifyRendering) {
        // Un unico propietario del perfil por sesion de Windows.
        SetLastError(ERROR_SUCCESS);
        singleInstanceMutex = CreateMutexW(nullptr, FALSE, L"Local\\VGI.Galaga3D.RogueSectors");
        const DWORD mutexError = GetLastError();
        if (!singleInstanceMutex) return FALSE;
        if (mutexError == ERROR_ALREADY_EXISTS) {
            CloseHandle(singleInstanceMutex);
            singleInstanceMutex = nullptr;
            return FALSE;
        }
    }
    SetCurrentDirectoryW(galaga::Renderer2D::executableDirectory().c_str());
    std::ofstream startup("startup.log");startup << "InitInstance" << std::endl;
	// Windows XP requiere InitCommonControlsEx() si un manifiesto de
	// aplicación especifica el uso de ComCtl32.dll versión 6 o posterior para habilitar
	// estilos visuales.  De lo contrario, se generará un error al crear ventanas.
	INITCOMMONCONTROLSEX InitCtrls;
	InitCtrls.dwSize = sizeof(InitCtrls);
	// Establecer para incluir todas las clases de control comunes que desee utilizar
	// en la aplicación.
	InitCtrls.dwICC = ICC_WIN95_CLASSES;
	InitCommonControlsEx(&InitCtrls);

	CWinAppEx::InitInstance();
    startup << "MFC initialized" << std::endl;


	// Inicializar bibliotecas OLE
	if (!AfxOleInit())
	{
		AfxMessageBox(IDP_OLE_INIT_FAILED);
		return FALSE;
	}
    oleInitialized = true;

	AfxEnableControlContainer();

	EnableTaskbarInteraction();

	// Se necesita AfxInitRichEdit2() para usar el control RichEdit
	// AfxInitRichEdit2();

	// Inicialización estándar
	// Si no utiliza estas funcionalidades y desea reducir el tamaño
	// del archivo ejecutable final, debe quitar
	// las rutinas de inicialización específicas que no necesite
	// Cambie la clave del Registro en la que se almacena la configuración
	// TODO: debe modificar esta cadena para que contenga información correcta
	// como el nombre de su compañía u organización
	SetRegistryKey(_T("VGI Galaga3D Rogue"));
	LoadStdProfileSettings(4);  // Cargar opciones de archivo INI estándar (incluidas las de la lista MRU)


	InitContextMenuManager();

	InitKeyboardManager();

	InitTooltipManager();
	CMFCToolTipInfo ttParams;
	ttParams.m_bVislManagerTheme = TRUE;
	theApp.GetTooltipManager()->SetTooltipParams(AFX_TOOLTIP_TYPE_ALL,
		RUNTIME_CLASS(CMFCToolTipCtrl), &ttParams);

	// Registrar las plantillas de documento de la aplicación.  Las plantillas de documento
	//  sirven como conexión entre documentos, ventanas de marco y vistas
	CMultiDocTemplate* pDocTemplate;
	pDocTemplate = new CMultiDocTemplate(IDR_EntornVGITYPE,
		RUNTIME_CLASS(CEntornVGIDoc),
		RUNTIME_CLASS(CChildFrame), // Marco MDI secundario personalizado
		RUNTIME_CLASS(CEntornVGIView));
	if (!pDocTemplate)
		return FALSE;
	AddDocTemplate(pDocTemplate);

	// Crear ventana de marco principal MDI
    EnableLoadWindowPlacement(FALSE);
	startup << "Creating frame" << std::endl;
    CMainFrame* pMainFrame = new CMainFrame;
	if (!pMainFrame || !pMainFrame->LoadFrame(IDR_MAINFRAME))
	{
		startup << "LoadFrame failed, Win32 error " << GetLastError() << std::endl;
        // Si falla la creación, MFC libera el marco en PostNcDestroy.
		return FALSE;
	}
	m_pMainWnd = pMainFrame;
    startup << "Frame ready" << std::endl;


	// Analizar línea de comandos para comandos Shell estándar, DDE, Archivo Abrir
	CCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);
    startup << "Shell command " << cmdInfo.m_nShellCommand << std::endl;



	// Enviar comandos especificados en la línea de comandos.  Devolverá FALSE si
	// la aplicación se inició con los modificadores /RegServer, /Register, /Unregserver o /Unregister.
	if (!ProcessShellCommand(cmdInfo))
		return FALSE;
	// La ventana principal se ha inicializado; mostrarla y actualizarla
	startup << "Document created" << std::endl;
    pMainFrame->SetDemoLayout(true);
    if(CString(GetCommandLineW()).Find(L"/verify-render")>=0) {
        auto child=pMainFrame->MDIGetActive();
        auto view=child?DYNAMIC_DOWNCAST(CEntornVGIView,child->GetActiveView()):nullptr;
        startup << "View " << (view?"ready":"missing") << std::endl;
        bool passed=view && view->VerifyDemoRendering();
        startup << "Verification " << passed << std::endl;
        verificationExitCode=passed?0:1;
        pMainFrame->DestroyWindow();
        return FALSE;
    }
    pMainFrame->SetTitle(L"Galaga 3D - Rogue Sectors");
    if(auto child=pMainFrame->MDIGetActive())if(auto doc=child->GetActiveDocument())doc->SetTitle(L"Galaga 3D - Rogue Sectors");
    // Un proyector de 1366 x 768 no tiene espacio para la ventana de sobremesa.
    // Ajustamos el primer encuadre al monitor donde Windows ha abierto el juego.
    MONITORINFO monitor{sizeof(MONITORINFO)};
    int showMode = m_nCmdShow;
    if (GetMonitorInfo(MonitorFromWindow(pMainFrame->GetSafeHwnd(), MONITOR_DEFAULTTONEAREST), &monitor)) {
        const CRect work(monitor.rcWork);
        const int width = 1320, height = 840;
        if (work.Width() >= width && work.Height() >= height) {
            pMainFrame->SetWindowPos(nullptr, work.left + (work.Width() - width) / 2,
                work.top + (work.Height() - height) / 2, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
        } else if (showMode == SW_SHOWNORMAL || showMode == SW_SHOWDEFAULT || showMode == SW_SHOW) {
            showMode = SW_SHOWMAXIMIZED;
        }
    }
    pMainFrame->ShowWindow(showMode);
    if(auto child=pMainFrame->MDIGetActive()){child->MDIMaximize();if(auto view=child->GetActiveView())view->SetFocus();}
	pMainFrame->UpdateWindow();

	return TRUE;
}

int CEntornVGIApp::ExitInstance()
{
	if (oleInitialized) {
        AfxOleTerm(FALSE);
        oleInitialized = false;
    }

	int result=CWinAppEx::ExitInstance();
    if (singleInstanceMutex) {
        CloseHandle(singleInstanceMutex);
        singleInstanceMutex = nullptr;
    }
    return verificationExitCode>=0?verificationExitCode:result;
}

bool CEntornVGIApp::ActivateExistingDocument()
{
    POSITION templatePosition = GetFirstDocTemplatePosition();
    while (templatePosition) {
        CDocTemplate* documentTemplate = GetNextDocTemplate(templatePosition);
        POSITION documentPosition = documentTemplate->GetFirstDocPosition();
        if (!documentPosition) continue;
        CDocument* document = documentTemplate->GetNextDoc(documentPosition);
        POSITION viewPosition = document->GetFirstViewPosition();
        if (viewPosition) {
            CView* view = document->GetNextView(viewPosition);
            if (CFrameWnd* frame = view->GetParentFrame()) {
                if (CMDIChildWnd* child = DYNAMIC_DOWNCAST(CMDIChildWnd, frame)) child->MDIActivate();
                frame->ActivateFrame(SW_RESTORE);
            }
            if (m_pMainWnd) {
                if (m_pMainWnd->IsIconic()) m_pMainWnd->ShowWindow(SW_RESTORE);
                m_pMainWnd->SetForegroundWindow();
            }
            view->SetFocus();
        }
        // Incluso durante la creacion de una vista, no duplicamos el documento.
        return true;
    }
    return false;
}

void CEntornVGIApp::OnSingleFileNew()
{
    if (!ActivateExistingDocument()) CWinAppEx::OnFileNew();
}

void CEntornVGIApp::OnSingleFileOpen()
{
    if (!ActivateExistingDocument()) CWinAppEx::OnFileOpen();
}

// Controladores de mensajes de CEntornVGIApp


// Cuadro de diálogo CAboutDlg utilizado para el comando Acerca de

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg() noexcept;

// Datos del cuadro de diálogo
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // Compatibilidad con DDX/DDV

// Implementación
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() noexcept : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()

// Comando de la aplicación para ejecutar el cuadro de diálogo
void CEntornVGIApp::OnAppAbout()
{
	CAboutDlg aboutDlg;
	aboutDlg.DoModal();
}

// Métodos para cargar o guardar personalizaciones de CEntornVGIApp

// F10 usa los paneles creados para esta versión. Al arrancar otra sesión,
// MFC puede recuperar menús y atajos, pero no una disposición antigua de paneles.
BOOL CEntornVGIApp::LoadState(LPCTSTR section, CFrameImpl*)
{
    return CWinAppEx::LoadState(section, static_cast<CFrameImpl*>(nullptr));
}

BOOL CEntornVGIApp::SaveState(LPCTSTR section, CFrameImpl*)
{
    return CWinAppEx::SaveState(section, static_cast<CFrameImpl*>(nullptr));
}

void CEntornVGIApp::PreLoadState()
{
	BOOL bNameValid;
	CString strName;
	bNameValid = strName.LoadString(IDS_EDIT_MENU);
	ASSERT(bNameValid);
	GetContextMenuManager()->AddMenu(strName, IDR_POPUP_EDIT);
	bNameValid = strName.LoadString(IDS_EXPLORER);
	ASSERT(bNameValid);
	GetContextMenuManager()->AddMenu(strName, IDR_POPUP_EXPLORER);
}

void CEntornVGIApp::LoadCustomState()
{
}

void CEntornVGIApp::SaveCustomState()
{
}

// Controladores de mensajes de CEntornVGIApp



