// Creates the precompiled header "bdefs.h" of MaterialMgr in WorldEdit (the library has no buffer checks). The original file is not known; the header is:
// in this compiler inline members of imported classes (std::string::c_str, CString) stay calls when they come from a
// precompiled header, and retail has those calls.
#include "bdefs.h"
