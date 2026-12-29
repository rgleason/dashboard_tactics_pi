#ifndef DIM_DIALOG_H
#define DIM_DIALOG_H

#include <wx/dialog.h>

// Gives a finished dialog dark colours when OpenCPN is in dusk or night mode.
// For Windows only: elsewhere OpenCPN leaves its dialogs to the system's dark
// mode, and Android has its own colours. By day nothing is changed.
void DimDialog(wxDialog* dialog);

#endif
