// A number that can be typed, or changed with two arrow buttons that are large
// enough for a finger. The arrows of wxSpinCtrl are too small for that.

#ifndef NUMBER_FIELD_H_
#define NUMBER_FIELD_H_

#include <wx/panel.h>
#include <wx/textctrl.h>
#include <wx/timer.h>

class NumberField : public wxPanel
{
public:
    // An arrow changes the number by step. Digits: how many after the decimal point.
    NumberField(wxWindow *parent, double least, double most, double value, double step = 1,
        int digits = 0);

    // What is typed there now, or the nearest number that is allowed
    double GetValue() const;
    int GetInt() const { return wxRound(GetValue()); }
    void SetValue(double value);

    // Also for the parts, which cover all of this
    void SetToolTip(const wxString& tip);
    // The widest text that is needed
    wxString LargestText() const;
    // Size of the part with the number. The arrows get the same height.
    void SetPartSizes(const wxSize& text, int arrowWidth);

private:
    class Arrow;

    wxString Shown(double value) const;
    void Step(int direction);
    void Press(int direction);
    void Release(bool moved);

    double m_least, m_most, m_value, m_step;
    int m_digits;
    wxTextCtrl *m_text;
    Arrow *m_down, *m_up;
    wxTimer m_repeat;          // while an arrow is held
    int m_direction, m_repeats;
    wxLongLong m_released;
};

#endif  // NUMBER_FIELD_H_
