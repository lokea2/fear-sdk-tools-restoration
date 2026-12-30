#include "bdefs.h"
#include "optionscontrols.h"

COptionsControls::COptionsControls() :
	m_bInvertMouseY(false),
	m_bZoomToCursor(false)
{
}

COptionsControls::~COptionsControls()
{
}

// Load/Save
BOOL COptionsControls::Load()
{
	m_bInvertMouseY	= GetBoolValue	("InvertMouseY",		FALSE) ? true : false;
	m_bZoomToCursor	= GetBoolValue	("ZoomToCursor",		FALSE) ? true : false;
	m_bOrbitAroundSel = GetBoolValue("OrbitAroundSel",		TRUE)  ? true : false;
	m_bAutoCaptureFocus = GetBoolValue("AutoCaptureFocus",	TRUE)  ? true : false;
	m_bRotateKeyTangents = GetBoolValue("RotateKeyTangents", TRUE) ? true : false;

	return TRUE;
}

BOOL COptionsControls::Save()
{
	SetBoolValue("InvertMouseY",	m_bInvertMouseY ? TRUE : FALSE);
	SetBoolValue("ZoomToCursor",	m_bZoomToCursor ? TRUE : FALSE);
	SetBoolValue("OrbitAroundSel",	m_bOrbitAroundSel ? TRUE : FALSE);
	SetBoolValue("AutoCaptureFocus", m_bAutoCaptureFocus ? TRUE : FALSE);
	SetBoolValue("RotateKeyTangents", m_bRotateKeyTangents ? TRUE : FALSE);

	return TRUE;
}

