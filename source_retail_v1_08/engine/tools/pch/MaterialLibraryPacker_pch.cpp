// Creates the precompiled header "MaterialLibraryPackerImpl.h" of MaterialLibraryPacker. The original file is not known; the header is:
// in this compiler inline members of imported classes (std::string::c_str, CString) stay calls when they come from a
// precompiled header, and retail has those calls.
#include <afxwin.h>
#include "MaterialLibraryPackerImpl.h"
