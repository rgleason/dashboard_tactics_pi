// Files that the user has chosen, on Android too

#ifndef LOCAL_FILE_H_
#define LOCAL_FILE_H_

#include <wx/datetime.h>
#include <wx/file.h>
#include <wx/string.h>
#include <wx/window.h>

// The path of a file that can be opened. On Android the file dialog returns an
// address like content://com.android.externalstorage.documents/document/... that
// only Android itself can read, and only until OpenCPN ends. So this makes a copy
// in the folder of the plugin and returns its path. Empty if it cannot be read.
// Any other path is returned as it is.
wxString LocalFile(const wxString& path);

// Opens a file to add text at its end, and makes it if there is none. On Android it
// can be such an address too. Empty tells if there is nothing in the file yet.
bool OpenToAppend(const wxString& path, wxFile *file, bool *empty);

// Asks for the file of a data export and opens it. Path is the file of the last time
// and becomes the chosen one. False if there is none; a file that cannot be written
// is reported to the user.
bool ChooseExportFile(wxString *path, wxFile *file, bool *empty);

// True once in every interval of so many seconds. A timer comes a little late each
// time and so skips a second now and then: testing the second itself loses lines.
// Last keeps the interval of the last time; -1 before the first.
bool ExportIsDue(const wxDateTime& now, int interval, long *last);

// The parts of such an address, public for tests: the address without a folder in
// front of it, or empty if there is none; the name of the file; and the
// path in the storage of the device, or empty if the address does not tell it.
wxString ContentAddress(const wxString& path);
wxString ContentName(const wxString& address);
wxString ContentPath(const wxString& address);

#endif  // LOCAL_FILE_H_
