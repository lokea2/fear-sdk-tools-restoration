// Creates the precompiled header "mrcstafx.h" of the docking bars (MRCEXT) of WorldEdit. The original file is not known; the header is:
// in this compiler inline members of imported classes (std::string::c_str, CString) stay calls when they come from a
// precompiled header, and retail has those calls.
#include "mrcstafx.h"
