// The edit control that shows the messages. (Class name is the authors' own.)
#ifndef __ABRICHEDITCTRL_H__
#define __ABRICHEDITCTRL_H__

class CABRichEditCtrl : public CRichEditCtrl
{
	DECLARE_DYNAMIC(CABRichEditCtrl)

public:
	CABRichEditCtrl();
	virtual ~CABRichEditCtrl();

protected:
	DECLARE_MESSAGE_MAP()

	// Nothing uses these 16 bytes, only the size of the class is known (name and type reconstructed)
	uint32	m_nUnused[4];
};

#endif
