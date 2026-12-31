// See number_field.h

#include "number_field.h"

#include <cmath>

#include <wx/wx.h>

#include "android_dialog.h"

// Drawn here, as the arrow of a choice list
class NumberField::Arrow : public wxPanel
{
public:
    Arrow(NumberField *field, int direction)
        : wxPanel(field, wxID_ANY), m_field(field), m_direction(direction), m_pressed(false)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, &Arrow::OnPaint, this);
#ifdef OWN_TITLE_ROW
        android_dialog::OnPress(this, [this]() { Press(); }, [this](bool moved) { Release(moved); });
#else
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent&) {
            if (!HasCapture()) CaptureMouse();
            Press();
        });
        // Windows sends this one in place of every second click of a fast series
        Bind(wxEVT_LEFT_DCLICK, [this](wxMouseEvent&) {
            if (!HasCapture()) CaptureMouse();
            Press();
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent& event) {
            if (HasCapture()) ReleaseMouse();
            Release(!GetClientRect().Contains(event.GetPosition()));
        });
        Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent&) { Release(true); });
#endif
    }
    bool AcceptsFocus() const override { return false; }

private:
    void Press()
    {
        m_pressed = true;
        Refresh();
        m_field->Press(m_direction);
    }
    void Release(bool moved)
    {
        if (!m_pressed) return;
        m_pressed = false;
        Refresh();
        m_field->Release(moved);
    }
    void OnPaint(wxPaintEvent&)
    {
        wxPaintDC dc(this);
#ifdef OWN_TITLE_ROW
        const android_dialog::Colours colours = android_dialog::OpenCPNColours();
        const wxColour back = colours.field, ink = colours.text;
#else
        // Of the box with the number, which dim_dialog.cpp makes dark at night
        const wxColour back = m_field->m_text->GetBackgroundColour(), ink = m_field->m_text->GetForegroundColour();
#endif
        auto mix = [&](double part) {
            return wxColour((unsigned char)wxRound(back.Red() + (ink.Red() - back.Red()) * part),
                (unsigned char)wxRound(back.Green() + (ink.Green() - back.Green()) * part),
                (unsigned char)wxRound(back.Blue() + (ink.Blue() - back.Blue()) * part));
        };
        const wxSize size = GetClientSize();
        dc.SetPen(wxPen(mix(0.5)));
        dc.SetBrush(wxBrush(m_pressed ? mix(0.25) : back));
        dc.DrawRectangle(0, 0, size.x, size.y);
        const int half = wxMax(3, wxMin(size.x, size.y) / 5);
        const int x = size.x / 2, y = size.y / 2, high = m_direction * (half + 1) / 2;
        dc.SetPen(wxPen(ink, wxMax(1, half / 3)));
        dc.DrawLine(x - half, y + high, x, y - high);
        dc.DrawLine(x, y - high, x + half + 1, y + high + m_direction);
    }

    NumberField *m_field;
    int m_direction;
    bool m_pressed;
};

NumberField::NumberField(wxWindow *parent, double least, double most, double value, double step,
    int digits)
    : wxPanel(parent, wxID_ANY), m_least(least), m_most(most), m_value(value), m_step(step),
      m_digits(digits), m_direction(0), m_repeats(0), m_released(0)
{
    m_text = new wxTextCtrl(this, wxID_ANY);
    m_down = new Arrow(this, -1);
    m_up = new Arrow(this, 1);
    wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(m_text, 0);
    sizer->Add(m_down, 0);
    sizer->Add(m_up, 0);
    SetSizer(sizer);
    SetValue(value);

#ifdef OWN_TITLE_ROW
    android_dialog::UseNumberKeyboard(m_text);   // the sizes come from SetUpDialog()
#else
#if wxCHECK_VERSION(3, 1, 3)
    wxSize size = m_text->GetSizeFromTextSize(m_text->GetTextExtent(LargestText() + "0"));
#else
    wxSize size(m_text->GetTextExtent(LargestText() + "000").x, -1);
#endif
    size.y = m_text->GetBestSize().y;
    SetPartSizes(size, size.y);
#endif

    m_text->Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) {
        SetValue(GetValue());
        event.Skip();
    });
    m_text->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& event) {
        if (event.GetKeyCode() == WXK_UP) Step(1);
        else if (event.GetKeyCode() == WXK_DOWN) Step(-1);
        else event.Skip();
    });
    m_repeat.Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
        // Held for long: ten steps at a time
        m_repeats++;
        Step(m_repeats > 20 ? 10 * m_direction : m_direction);
        if (m_repeats == 1) m_repeat.Start(80);
    });
}

wxString NumberField::Shown(double value) const
{
    return wxString::Format("%.*f", m_digits, value);
}

wxString NumberField::LargestText() const
{
    const wxString least = Shown(m_least), most = Shown(m_most);
    return least.length() > most.length() ? least : most;
}

double NumberField::GetValue() const
{
    wxString text = m_text->GetValue();
    // As it was given, with all of its digits
    if (text == Shown(m_value)) return m_value;
    double value;
    text.Trim().Trim(false).Replace(",", ".");
    if (!text.ToCDouble(&value) || !std::isfinite(value)) return m_value;
    return wxMax(m_least, wxMin(m_most, value));
}

void NumberField::SetValue(double value)
{
    m_value = wxMax(m_least, wxMin(m_most, value));
    if (m_text->GetValue() != Shown(m_value)) m_text->ChangeValue(Shown(m_value));
}

void NumberField::Step(int direction)
{
    // To a whole number of digits, or many steps would add up small errors
    const double digits = std::pow(10.0, m_digits);
    SetValue(std::floor((GetValue() + direction * m_step) * digits + 0.5) / digits);
}

void NumberField::Press(int direction)
{
    m_direction = direction;
    m_repeats = 0;
    m_repeat.StartOnce(500);
}

void NumberField::Release(bool moved)
{
    m_repeat.Stop();
    // Not if the finger was scrolling the page. And one touch can arrive twice, as a
    // touch and as a mouse click.
    const wxLongLong now = wxGetLocalTimeMillis();
    const bool twice = now - m_released < 60;
    m_released = now;
    if (m_repeats == 0 && !moved && !twice) Step(m_direction);
}

void NumberField::SetToolTip(const wxString& tip)
{
    m_text->SetToolTip(tip);
    m_down->SetToolTip(tip);
    m_up->SetToolTip(tip);
}

void NumberField::SetPartSizes(const wxSize& text, int arrowWidth)
{
    m_text->SetMinSize(text);
    m_down->SetMinSize(wxSize(arrowWidth, text.y));
    m_up->SetMinSize(wxSize(arrowWidth, text.y));
    SetMinSize(wxSize(text.x + 2 * arrowWidth, text.y));
    Layout();
}
