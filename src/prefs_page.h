// What the pages of the preferences are made of, on Android and elsewhere

#ifndef PREFS_PAGE_H_
#define PREFS_PAGE_H_

#include <vector>

#include <wx/wx.h>
#include <wx/fontpicker.h>
#include <wx/listctrl.h>
#include <wx/notebook.h>
#include <wx/scrolwin.h>

#include "android_dialog.h"
#include "number_field.h"

// Android's own controls for these cannot be used well with a finger
#ifdef OWN_TITLE_ROW
typedef android_dialog::FontChoice FontPicker;
typedef android_dialog::TouchList NameList;
typedef android_dialog::RadioChoice RadioButton;
#else
typedef wxFontPickerCtrl FontPicker;
typedef wxListCtrl NameList;
typedef wxRadioButton RadioButton;
#endif

// A page, which scrolls when it does not fit. Its controls go into PageContents().
#ifdef OWN_TITLE_ROW
typedef android_dialog::ScrolledPage PrefsPage;
inline wxPanel *PageContents( PrefsPage *page ) { return page->Contents(); }
#else
typedef wxScrolledWindow PrefsPage;
inline wxPanel *PageContents( PrefsPage *page ) { return page; }
#endif

inline PrefsPage *NewPrefsPage( wxNotebook *notebook )
{
#ifdef OWN_TITLE_ROW
    return new PrefsPage( notebook );
#else
    PrefsPage *page = new PrefsPage( notebook, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                     wxTAB_TRAVERSAL | wxHSCROLL | wxVSCROLL );
    const int step = page->FromDIP( 10 );
    page->SetScrollRate( step, step );
    return page;
#endif
}

// A size for a screen without scaling, in the pixels of this window's screen
inline int ScreenPixels( const wxWindow *window, int size )
{
#ifdef OWN_TITLE_ROW
    wxUnusedVar( window );
    return wxRound( size * android_dialog::ScreenScale() );
#else
    return window->FromDIP( size );
#endif
}

inline FontPicker *NewFontPicker( wxWindow *parent, const wxFont& font )
{
#ifdef OWN_TITLE_ROW
    return new FontPicker( parent, font );
#else
    return new FontPicker( parent, wxID_ANY, font );
#endif
}

// Gives the controls the same width: that of the first one, or of the widest one
inline void SameWidth( const std::vector<wxWindow*>& controls, bool first = false )
{
    int width = controls[0]->GetEffectiveMinSize().x;
    if( !first )
        for( wxWindow *control : controls )
            width = wxMax( width, control->GetEffectiveMinSize().x );
    for( wxWindow *control : controls )
        control->SetMinSize( wxSize( width, control->GetEffectiveMinSize().y ) );
}

#ifdef OWN_TITLE_ROW
// One below the other: a phone is not wide enough for two texts side by side
static const int OPTION_COLUMNS = 1;
// Size of the icons + and -
static const int BUTTON_ICON = 10;
#else
static const int OPTION_COLUMNS = 2;
static const int BUTTON_ICON = 20;
#endif

#endif  // PREFS_PAGE_H_
