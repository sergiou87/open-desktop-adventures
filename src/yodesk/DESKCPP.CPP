// Origin: fn_004143d0, fn_00414950, fn_00414960, fn_004149a0, fn_00414a10, fn_00414a80, fn_00414a90, fn_00414aa0, fn_00414b60, fn_00414390, fn_004143a0, fn_004143c0, fn_004143e0, fn_00414460, fn_004144e0, fn_004144f0, fn_00414510, fn_00414570, fn_00421d80, fn_00421db0
#include <afxwin.h>         // AppWizard stdafx set
#include <afxext.h>
#include <afxcmn.h>
#include <stdio.h>
#include <stdlib.h>

#include "DESKCPP.H"
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "MAINFRM.H"
#include "MMX.H"
#ifndef ODA_PORTABLE
#include "CPUPROBE.H"
#endif

class CAboutDlg : public CDialog {
public:
    CAboutDlg(CWnd* pParent = NULL);
    enum { IDD = 100 };
protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    DECLARE_MESSAGE_MAP()
};

// Real startup .wld filename; its producer/consumer are independently observed.
// The separate14-byte compiler atexit registration earns no primary-body credit.
// VC4.2 ignores /ORDER for these private lifetime sections; their native
// placement remains explicit working-layout debt, without padding or wrappers.
// VC4.2 orders .bss by name; the original layout (theApp, this string, the
// static pWndPrev, gMmxAvailable, the flag, the guard) fixes these unknown names.
CString g_strOpenWld;

// Original startup sets this flag for its real .wld filename.
BOOL g_bOpenWld;

// Original .bss places this flag (VA 0x45a628) among DESKCPP's globals.
BOOL gMmxAvailable;

BEGIN_MESSAGE_MAP(CDeskcppApp, CWinApp)
    ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
    ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
    ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
    ON_COMMAND(ID_HELP_INDEX, CWinApp::OnHelpIndex)
    ON_COMMAND(ID_HELP_USING, CWinApp::OnHelpUsing)
    ON_COMMAND(ID_HELP, CWinApp::OnHelpIndex)
    ON_COMMAND(ID_CONTEXT_HELP, CWinApp::OnHelpIndex)
    ON_COMMAND(ID_DEFAULT_HELP, CWinApp::OnHelpIndex)
END_MESSAGE_MAP()

CDeskcppApp::CDeskcppApp()
{
}

#if !_SPANISH
// English's constructor writes the App-side current-document pointer at0x4570cc.
CDeskcppDoc *g_pDoc = NULL;
#endif

CDeskcppApp theApp;

#include "RESOURCE.H"

BOOL CDeskcppApp::InitInstance()
{
    if (m_hPrevInstance != NULL)
        return FALSE;

    g_bOpenWld = FALSE;
    g_strOpenWld = "";
    CString strTitle;
    strTitle.LoadString(AFX_IDS_APP_TITLE);
    static CWnd *pWndPrev = CWnd::FindWindow(NULL, strTitle);
    if (pWndPrev != NULL)
    {
        CWnd *pWndChild = pWndPrev->GetLastActivePopup();
        pWndPrev->BringWindowToTop();
        if (pWndPrev->IsIconic())
            pWndPrev->ShowWindow(SW_RESTORE);
        if (pWndPrev != pWndChild)
            pWndChild->BringWindowToTop();
        return FALSE;
    }

    gMmxAvailable = FALSE;
#ifndef ODA_PORTABLE
    // Approved original hardware probe [0x41467d,0x4146b5).
    // The original leaves the EFLAGS ID bit toggled.
    __asm
    {
        pushad
        pushfd
        pop eax
        mov ecx, eax
        xor eax, 200000h
        push eax
        popfd
        pushfd
        pop eax
        xor eax, ecx
        jz CpuNoMmx
        mov eax, 1
        YODA_CPU_CPUID
        test edx, 800000h
        jnz CpuHasMmx
    CpuNoMmx:
        mov eax, 0
        mov gMmxAvailable, eax
        jmp CpuProbeDone
    CpuHasMmx:
        mov eax, 1
        mov gMmxAvailable, eax
    CpuProbeDone:
        popad
    }
#endif

    WORD version = LOWORD(::GetVersion());
    int minorVersion = HIBYTE(version);
    if (LOBYTE(version) == 3 && minorVersion < 20)
    {
        m_mci = 30;
        int playMusic = GetProfileInt("OPTIONS", "PlayMusic", -1);
        int midiLoad = GetProfileInt("OPTIONS", "MIDILoad", -1);
        if (playMusic == 1 && midiLoad == -1)
        {
            AfxMessageBox(IDS_MSG_MIDI_PLAYBACK_DISABLED);
            WriteProfileInt("OPTIONS", "PlayMusic", 0);
        }
        else if (midiLoad == 1)
            WriteProfileInt("OPTIONS", "MIDILoad", -1);
    }
    else
        m_mci = 40;

    char directory[300];
    char filename[300];
    char drive[4];
    ::GetModuleFileName(NULL, filename, sizeof filename);
    _splitpath(filename, drive, directory, NULL, NULL);
    _makepath(filename, drive, directory, NULL, NULL);
    m_strDataPath = filename;
    if (m_strDataPath[m_strDataPath.GetLength() - 1] != '\\')
        m_strDataPath += "\\";
    m_strDataPath += "YODESK.DTA";

    HDC dc = ::GetDC(NULL);
    short bitsPerPixel = (short)::GetDeviceCaps(dc, BITSPIXEL);
    ::ReleaseDC(NULL, dc);
    if (bitsPerPixel < 8)
    {
        AfxMessageBox(IDS_MSG_256_COLORS_REQUIRED);
        return FALSE;
    }

    AddDocTemplate(new CSingleDocTemplate(2,
        RUNTIME_CLASS(CDeskcppDoc),
        RUNTIME_CLASS(CMainFrame),
        RUNTIME_CLASS(CDeskcppView)));
    OnFileNew();
    if (*m_lpCmdLine)
    {
        CString command;
        command = m_lpCmdLine;
        command.MakeUpper();
        if (command.Find("OPEN ") >= 0)
            command = command.Right(command.GetLength() - 5);
        if (command.Find(".WLD") > 0)
        {
            g_bOpenWld = TRUE;
            g_strOpenWld = command;
        }
    }
    return TRUE;
}

BOOL CDeskcppApp::OnIdle(LONG lCount)
{
    return CWinApp::OnIdle(lCount);
}

void CDeskcppApp::WriteLog(const char* pszText)
{
    FILE* pFile = fopen("c:\\yodalog.txt", "at");
    fputs(pszText, pFile);
    fflush(pFile);
    fclose(pFile);
}

CAboutDlg::CAboutDlg(CWnd* pParent) : CDialog(CAboutDlg::IDD, pParent)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()

// Native extent: 105 bytes plus the implicit 73-byte destructor; IDA's
// original 177-byte range includes only part of that separate destructor.
void CDeskcppApp::OnAppAbout()
{
    CAboutDlg aboutDlg(AfxGetApp()->m_pMainWnd);
    aboutDlg.DoModal();
}

BOOL CAboutDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();
    return TRUE;
}
