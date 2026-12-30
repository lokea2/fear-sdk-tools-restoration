// MaterialPropertyCtrlWnd.h : the list with the parameters of a material
//
#ifndef __MATERIALPROPERTYCTRLWND_H__
#define __MATERIALPROPERTYCTRLWND_H__

#include <vector>
#include "autotooltipctrl.h"
#include "materialinstanceparam.h"

//control limits
#define MAX_PROPS_PER_GROUP			512

//this is the number of controls that each property can have.
#define MAX_CONTROLS_PER_PROP		2

//a parameter that is displayed in the list
struct SMaterialProperty
{
	SMaterialProperty();
	~SMaterialProperty();

	bool					m_bEnabled;

	//set if the user changed the value
	bool					m_bModified;

	CMaterialInstanceParam*	m_pParam;
};
typedef std::vector<SMaterialProperty*> TMaterialPropertyList;

/////////////////////////////////////////////////////////////////////////////
// CMaterialPropertyCtrlWnd window

class CMaterialPropertyCtrlWnd : public CWnd
{
// Construction
public:
	CMaterialPropertyCtrlWnd();
	virtual ~CMaterialPropertyCtrlWnd();

	//determines the height of the m_Font object
	uint32			GetFontHeight();

	//determines the absolute height (this includes the descending area)
	uint32			GetAbsoluteFontHeight();

	//called when the properties need to be recreated
	BOOL			CreatePropertyList(TMaterialPropertyList* pPropList);

	//frees all the properties from this window and erases all attachements to the list
	BOOL			EmptyPropertyList();

	//called to update the enabled status of the controls
	BOOL			UpdateControlEnabledStatus();

	//called to update the values inside of the controls of a property
	BOOL			UpdateControlValues(uint32 nPropIndex);

	//called when a property has been modified
	BOOL			PropertyModified(uint32 nPropIndex);

	//the font for all the items
	CFont			m_Font;

// Overrides
	//{{AFX_VIRTUAL(CMaterialPropertyCtrlWnd)
	protected:
	virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
	//}}AFX_VIRTUAL

	// Generated message map functions
protected:
	//{{AFX_MSG(CMaterialPropertyCtrlWnd)
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnPaint();
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:

	//finds the maximum width of the names in pixels
	uint32			FindMaxNameWidth(TMaterialPropertyList* pPropList);

	//removes all the controls from the tool tip mgr
	void			RemoveTooltips();

	//sets all the control pointers to NULL
	void			SetAllControlsToNull();

	//creates the appropriate controls for a property
	void			CreatePropertyControls(CMaterialInstanceParam* pParam, uint32 nProp, uint32 nID, const CRect& rArea);

	//fills a list with the surfaces that the game has
	void			PopulateSurfaceList(CComboBox* pComboBox);

	//member data

	//the list of static controls for the item name
	CStatic*				m_pPropName[MAX_PROPS_PER_GROUP];

	//the properties that are displayed
	TMaterialPropertyList*	m_pPropList;

	//the controls for each property
	CWnd*					m_pPropControl[MAX_PROPS_PER_GROUP][MAX_CONTROLS_PER_PROP];

	//the number of properties that appear on a page (used for scrolling)
	uint32					m_nPropsPerPage;

	CAutoToolTipCtrl		m_ToolTip;
};

/////////////////////////////////////////////////////////////////////////////

#endif
