// FilterTreeCtrl.h : a tree with check boxes, where a box can also be crossed out
// (the name of the class is the authors', the others are ours)

#ifndef __FILTERTREECTRL_H__
#define __FILTERTREECTRL_H__

class CFilterTreeCtrl : public CTreeCtrl
{
	DECLARE_DYNAMIC(CFilterTreeCtrl)

public:

	CFilterTreeCtrl();
	virtual ~CFilterTreeCtrl();

	//makes the pictures of the boxes
	bool			CreateStateImages();

protected:

	bool			CreateThemedStateImages();
	bool			CreateClassicStateImages();

	DECLARE_MESSAGE_MAP()
	afx_msg void	OnKeyDown(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnDblclk(NMHDR* pNMHDR, LRESULT* pResult);

	CImageList		m_StateImageList;
};

#endif  // __FILTERTREECTRL_H__
