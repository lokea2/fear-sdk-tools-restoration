#ifndef __DIALOGSIZECTRL_H__
#define __DIALOGSIZECTRL_H__

#include <afxwin.h>
#include <vector>

// The registration and resize member names are inferred.
class DialogSizeCtrl
{
public:
	enum EAnchor
	{
		eAnchor_Near,
		eAnchor_Far,
		eAnchor_Center
	};

	DialogSizeCtrl();
	~DialogSizeCtrl();

	bool Initialize(CWnd* pParent);
	bool AddControl(UINT nID, signed char nLeft, signed char nTop, signed char nRight, signed char nBottom);
	void Resize();
	bool IsInitialized() const { return m_pParent != NULL; }

private:
	struct SControl
	{
		UINT m_nID;
		signed char m_nLeft;
		signed char m_nTop;
		signed char m_nRight;
		signed char m_nBottom;
		CRect m_rcOriginal;
	};

	CWnd* m_pParent;
	CRect m_rcOriginal;
	std::vector<SControl> m_Controls;
};

#endif
