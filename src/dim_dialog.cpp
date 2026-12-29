#include <wx/wxprec.h>
#include <wx/wx.h>

#include "dim_dialog.h"

#ifdef __WXMSW__

#include <cmath>

#include <wx/dcbuffer.h>
#include <wx/dynlib.h>
#include <wx/listctrl.h>
#include <wx/notebook.h>
#include <wx/spinctrl.h>

#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>

#include "ocpn_plugin.h"

namespace {

struct Colours {
  wxColour back, field, button, text;
};

double Brightness(const wxColour& c) {
  return 0.05 + 0.2126 * std::pow(c.Red() / 255.0, 2.2) +
         0.7152 * std::pow(c.Green() / 255.0, 2.2) +
         0.0722 * std::pow(c.Blue() / 255.0, 2.2);
}

wxColour Shade(const wxColour& c, double part) {
  return wxColour((unsigned char)wxMin(255, wxRound(c.Red() * part)),
                  (unsigned char)wxMin(255, wxRound(c.Green() * part)),
                  (unsigned char)wxMin(255, wxRound(c.Blue() * part)));
}

// The tabs, which Windows can only draw in its own light colours
void PaintTabs(wxNotebook* book, const Colours& c) {
  wxAutoBufferedPaintDC dc(book);
  dc.SetBackground(wxBrush(c.back));
  dc.Clear();
  dc.SetFont(book->GetFont());
  dc.SetTextForeground(c.text);
  for (size_t i = 0; i < book->GetPageCount(); i++) {
    RECT r;
    if (!TabCtrl_GetItemRect((HWND)book->GetHandle(), (int)i, &r)) continue;
    const bool shown = (int)i == book->GetSelection();
    const wxRect tab(r.left, r.top, r.right - r.left, r.bottom - r.top);
    dc.SetPen(wxPen(Shade(c.back, 1.5)));
    dc.SetBrush(wxBrush(shown ? c.back : c.field));
    dc.DrawRectangle(tab);
    if (shown) {
      dc.SetPen(wxPen(c.text, book->FromDIP(2)));
      dc.DrawLine(tab.x + 1, tab.y + 1, tab.GetRight(), tab.y + 1);
    }
    dc.DrawLabel(book->GetPageText(i), tab, wxALIGN_CENTRE);
  }
}

// Windows' own mark of the chosen line can hardly be seen on a dark list, so
// that line gets another background. A list asks its parent for its colours.
LRESULT CALLBACK ListParentProc(HWND window, UINT message, WPARAM wParam,
                                LPARAM lParam, UINT_PTR list,
                                DWORD_PTR chosen) {
  if (message == WM_NOTIFY) {
    const NMHDR* header = (const NMHDR*)lParam;
    if (header->hwndFrom == (HWND)list && header->code == NM_CUSTOMDRAW) {
      NMLVCUSTOMDRAW* draw = (NMLVCUSTOMDRAW*)lParam;
      if (draw->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
      if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT &&
          ListView_GetItemState((HWND)list, draw->nmcd.dwItemSpec,
                                LVIS_SELECTED)) {
        draw->nmcd.uItemState &= ~CDIS_SELECTED;
        draw->clrTextBk = (COLORREF)chosen;
      }
      return CDRF_DODEFAULT;
    }
  } else if (message == WM_NCDESTROY) {
    ::RemoveWindowSubclass(window, ListParentProc, list);
  }
  return ::DefSubclassProc(window, message, wParam, lParam);
}

void DimChildren(wxWindow* window, const Colours& c) {
  for (wxWindow* child : window->GetChildren()) {
    if (child->IsTopLevel()) continue;
    wxColour back = c.back;
    if (wxDynamicCast(child, wxTextCtrl) || wxDynamicCast(child, wxListCtrl) ||
        wxDynamicCast(child, wxSpinCtrl) || wxDynamicCast(child, wxChoice))
      back = c.field;
    else if (wxDynamicCast(child, wxButton))
      back = c.button;
    // The dark looks of Windows 10 and 11 for arrows, boxes and scroll bars. An
    // older Windows does not have them and keeps the light ones.
    if (!wxDynamicCast(child, wxNotebook) && !wxDynamicCast(child, wxStaticBox))
      ::SetWindowTheme((HWND)child->GetHandle(),
                       wxDynamicCast(child, wxChoice) ? L"DarkMode_CFD"
                                                      : L"DarkMode_Explorer",
                       NULL);
    child->SetBackgroundColour(back);
    child->SetForegroundColour(c.text);
    if (wxNotebook* book = wxDynamicCast(child, wxNotebook)) {
      book->SetBackgroundStyle(wxBG_STYLE_PAINT);
      book->Bind(wxEVT_PAINT, [book, c](wxPaintEvent&) { PaintTabs(book, c); });
    }
    if (wxDynamicCast(child, wxListCtrl))
      ::SetWindowSubclass(::GetParent((HWND)child->GetHandle()), ListParentProc,
                          (UINT_PTR)child->GetHandle(),
                          (DWORD_PTR)Shade(c.back, 1.3).GetPixel());
    DimChildren(child, c);
  }
}

// Windows 10 and 11: a dark title bar
void DimTitleBar(wxDialog* dialog) {
  typedef HRESULT(WINAPI * SetAttribute)(HWND, DWORD, LPCVOID, DWORD);
  wxDynamicLibrary dwm("dwmapi.dll", wxDL_DEFAULT | wxDL_QUIET);
  if (!dwm.IsLoaded() || !dwm.HasSymbol("DwmSetWindowAttribute")) return;
  SetAttribute set = (SetAttribute)dwm.GetSymbol("DwmSetWindowAttribute");
  const BOOL dark = TRUE;
  const DWORD useDarkMode = 20;  // DWMWA_USE_IMMERSIVE_DARK_MODE
  set((HWND)dialog->GetHandle(), useDarkMode, &dark, sizeof dark);
}

}  // namespace

void DimDialog(wxDialog* dialog) {
  // With a dark Windows theme the dialog is dark already
  if (wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW).Red() < 128) return;
  Colours c;
  if (!GetGlobalColor("DILG0", &c.back) || !c.back.IsOk()) return;
  if (Brightness(c.back) > 0.4) return;  // day
  c.field = Shade(c.back, 0.7);
  c.button = Shade(c.back, 0.55);
  // OpenCPN's text colours can hardly be read on its background. A grey that is
  // just light enough:
  int grey = 130;
  while (grey < 255 && Brightness(wxColour(grey, grey, grey)) <
                           4.5 * Brightness(c.back))
    grey += 5;
  c.text = wxColour(grey, grey, grey);

  dialog->SetBackgroundColour(c.back);
  dialog->SetForegroundColour(c.text);
  DimChildren(dialog, c);
  DimTitleBar(dialog);
}

#else

void DimDialog(wxDialog*) {}

#endif
