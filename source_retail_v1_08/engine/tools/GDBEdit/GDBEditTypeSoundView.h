// The value type Sound in the list: the same as the view of the files. (Names ours; the exe has the code in a file of its own.)
#ifndef __GDBEDITTYPESOUNDVIEW_H__
#define __GDBEDITTYPESOUNDVIEW_H__

#include "GDBEditTypeFileView.h"

class CGDBEditTypeSoundView : public CGDBEditTypeFileView
{
public:
	CGDBEditTypeSoundView(CGDBEditTypeFile* pParentType, CGDBEditListViewList* pList);
};

#endif
