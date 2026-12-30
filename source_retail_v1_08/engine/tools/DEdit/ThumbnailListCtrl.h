// ThumbnailListCtrl.h: list control that shows thumbnails, which are loaded in the idle time
//
//////////////////////////////////////////////////////////////////////

#ifndef __THUMBNAILLISTCTRL_H__
#define __THUMBNAILLISTCTRL_H__

class CThumbnailListCtrl
{
public:

	//lets one of the lists load a thumbnail. Returns if there was something to do

	//loads the next thumbnail of this list
	bool			OnIdle();
};

#endif  // __THUMBNAILLISTCTRL_H__
