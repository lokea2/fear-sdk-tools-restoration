// Creates the precompiled header "stringeditcreatormgr.h" of StringEditPacker. The original file is not known; the header is
// precompiled because retail calls the imported std::string::c_str in stringeditcreatormgr.cpp, which a precompiled header
// keeps as a call; StringTable.cpp, which inlines it, is built without the header.
#include "stringeditcreatormgr.h"
