#include <iostream>
#include <memory>
#include <stdexcept>
#include <type_traits>

#include <afxwin.h>
#include "DESKCPP.H"
#include "DESKDOC.H"
#include "MAINFRM.H"
#include "WAVEPUMP.H"

// Model another engine's original names without modifying either game's rules.
class CDeskcppApp : public CWinApp
{
};
class CMainFrame : public CFrameWnd
{
};
class CDeskcppDoc : public CDocument
{
  public:
    int soundCommands = 0;
    void OnOptionsSound() { ++soundCommands; }
    DECLARE_DYNCREATE(CDeskcppDoc)
    DECLARE_MESSAGE_MAP()
};

IMPLEMENT_DYNCREATE(CDeskcppDoc, CDocument)
BEGIN_MESSAGE_MAP(CDeskcppDoc, CDocument)
    ON_COMMAND(0x8000, OnOptionsSound)
END_MESSAGE_MAP()

CDeskcppDoc *g_pDoc = nullptr;
CString g_strOpenWld("other-engine.wld");
BOOL g_bOpenWld = TRUE;
UINT __cdecl WavePumpThread(LPVOID) { return 87; }

namespace
{
class View : public CView
{
  public:
    void OnDraw(CDC *) override {}
};

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

CRuntimeClass *yoda_document_class()
{
    using oda::yoda::CDeskcppDoc;
    return RUNTIME_CLASS(CDeskcppDoc);
}

void independent_documents()
{
    auto *otherClass = RUNTIME_CLASS(CDeskcppDoc);
    auto *yodaClass = yoda_document_class();
    check(otherClass != yodaClass &&
              std::string(otherClass->m_lpszClassName) == yodaClass->m_lpszClassName,
          "same original class names must have distinct runtime-class records");
    std::unique_ptr<CDeskcppDoc> other(static_cast<CDeskcppDoc *>(otherClass->CreateObject()));
    g_pDoc = other.get();
    std::unique_ptr<oda::yoda::CDeskcppDoc> yoda(
        static_cast<oda::yoda::CDeskcppDoc *>(yodaClass->CreateObject()));
    check(other->IsKindOf(otherClass) && !other->IsKindOf(yodaClass) && yoda->IsKindOf(yodaClass) &&
              !yoda->IsKindOf(otherClass),
          "runtime creation must not select the other engine's class");
    check(g_pDoc == other.get() && oda::yoda::g_pDoc == yoda.get(),
          "Yoda document construction must update only its own global");

    CFrameWnd frame;
    View view;
    const RECT bounds{0, 0, 32, 32};
    check(frame.Create(nullptr, "Synthetic engine routing", WS_VISIBLE, bounds, nullptr, 1),
          "frame creation");
    check(view.Create(nullptr, "View", WS_VISIBLE | WS_CHILD, bounds, &frame, AFX_IDW_PANE_FIRST),
          "view creation");
    frame.SetActiveView(&view, FALSE);
    view.m_pDocument = other.get();
    view.SendMessage(WM_COMMAND, 0x8000, 0);
    check(other->soundCommands == 1 && yoda->soundEnabled == 1,
          "foreign command routing must not invoke Yoda's same-named handler");
    view.m_pDocument = yoda.get();
    view.SendMessage(WM_COMMAND, 0x8000, 0);
    check(other->soundCommands == 1 && yoda->soundEnabled == 0,
          "Yoda command routing must retain its own message map and handler");
    view.m_pDocument = nullptr;
    frame.SetActiveView(nullptr, FALSE);
    check(view.DestroyWindow() && frame.DestroyWindow(), "window teardown");
    g_pDoc = nullptr;
}

void independent_globals()
{
    oda::yoda::g_strOpenWld = "yoda.wld";
    oda::yoda::g_bOpenWld = FALSE;
    check(g_strOpenWld == "other-engine.wld" && g_bOpenWld == TRUE,
          "Yoda globals must not alias another engine's globals");
    check(&WavePumpThread != &oda::yoda::WavePumpThread && WavePumpThread(nullptr) == 87,
          "same-named game functions must have separate linkage");
    static_assert(!std::is_same_v<CDeskcppApp, oda::yoda::CDeskcppApp>);
    static_assert(!std::is_same_v<CMainFrame, oda::yoda::CMainFrame>);
}
} // namespace

int main()
{
    try {
        check(AfxGetApp() == nullptr, "linking engines must not activate an application");
        independent_documents();
        independent_globals();
        std::cout << "Yoda class, message-map, global, and function isolation passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
