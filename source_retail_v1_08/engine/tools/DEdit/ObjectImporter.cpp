//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// ObjectImporter.cpp: implementation of the CObjectImporter class.
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "objectimporter.h"
#include "dedit.h"
#include <afxtempl.h>

#include "edithelpers.h"
#include "editregion.h"
#include "regiondoc.h"
#include "importobjectdlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

// The text that is between the name and the type of an object
#define NAME_TYPE_SEPARATOR		"___"

// The maximum number of objects with the same name
#define MAX_OBJECTS				128

// The value of the property that is being updated
static char g_szValue[256];

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CObjectImporter::CObjectImporter()
{
	// Remove all of the tags
	m_tagArray.RemoveAll();	
}

CObjectImporter::~CObjectImporter()
{

}

/************************************************************************/
// Parses the name_type string into separate strings
bool CObjectImporter::ParseNameAndType(const char *pszNameAndType, CString &sName, CString &sType)
{
	CString sNameAndType(pszNameAndType);

	int nSeparator=sNameAndType.Find(NAME_TYPE_SEPARATOR);
	if (nSeparator == -1)
	{
		return false;
	}

	sType=sNameAndType.Left(nSeparator);
	sName=sNameAndType.Right(sNameAndType.GetLength() - nSeparator - 3);

	return true;
}

/************************************************************************/
// Updates a string property
bool CObjectImporter::UpdateStringProperty(CStringProp *pStringProp, const char *pszSection)
{
	if (!pStringProp)
	{
		return false;
	}

	GetPrivateProfileString(pszSection, pStringProp->GetName(), "", g_szValue, LTARRAYSIZE(g_szValue), m_sFilename);

	int nLength=strlen(g_szValue);
	if (nLength == 0)
	{
		return false;
	}

	pStringProp->SetString(g_szValue);

	return true;
}

/************************************************************************/
// Updates a real property
bool CObjectImporter::UpdateRealProperty(CRealProp *pRealProp, const char *pszSection)
{
	if (!pRealProp)
	{
		return false;
	}

	GetPrivateProfileString(pszSection, pRealProp->GetName(), "", g_szValue, LTARRAYSIZE(g_szValue), m_sFilename);

	int nLength=strlen(g_szValue);
	if (nLength == 0)
	{
		return false;
	}

	pRealProp->SetValue((float)atof(g_szValue));

	return true;
}

/************************************************************************/
// Updates a bool property
bool CObjectImporter::UpdateBoolProperty(CBoolProp *pBoolProp, const char *pszSection)
{
	if (!pBoolProp)
	{
		return false;
	}

	GetPrivateProfileString(pszSection, pBoolProp->GetName(), "", g_szValue, LTARRAYSIZE(g_szValue), m_sFilename);

	int nLength=strlen(g_szValue);
	if (nLength == 0)
	{
		return false;
	}

	pBoolProp->SetValue(LTStrIEquals(g_szValue, "true"));

	return true;
}

/************************************************************************/
// Updates a command property
bool CObjectImporter::UpdateCommandProperty(CCommandProp *pCommandProp, const char *pszSection)
{
	if (!pCommandProp)
	{
		return false;
	}

	GetPrivateProfileString(pszSection, pCommandProp->GetName(), "", g_szValue, LTARRAYSIZE(g_szValue), m_sFilename);

	int nLength=strlen(g_szValue);
	if (nLength == 0)
	{
		return false;
	}

	pCommandProp->SetString(g_szValue);

	return true;
}

/************************************************************************/
// Updates a string id property (nothing calls it; the name of the function is ours)
bool CObjectImporter::UpdateStringIDProperty(CStringIDProp *pStringIDProp, const char *pszSection)
{
	if (!pStringIDProp)
	{
		return false;
	}

	GetPrivateProfileString(pszSection, pStringIDProp->GetName(), "", g_szValue, LTARRAYSIZE(g_szValue), m_sFilename);

	int nLength=strlen(g_szValue);
	if (nLength == 0)
	{
		return false;
	}

	pStringIDProp->SetString(g_szValue);

	return true;
}

/************************************************************************/
// Converts a string in the form of <x,y,z> to a vector
LTVector CObjectImporter::ParseVector(const char *pszVector)
{
	static char s_szBuffer[256];

	LTVector vResult(0.0f, 0.0f, 0.0f);

	LTStrCpy(s_szBuffer, pszVector, LTARRAYSIZE(s_szBuffer));

	char *pszToken;
	if (s_szBuffer[0] == '<')
	{
		pszToken=strtok(&s_szBuffer[1], ",");
	}
	else
	{
		strtok(s_szBuffer, "<");
		pszToken=strtok(NULL, ",");
	}

	if (pszToken)
	{
		vResult.x=(float)atof(pszToken);

		pszToken=strtok(NULL, ",");
		if (pszToken)
		{
			vResult.y=(float)atof(pszToken);

			pszToken=strtok(NULL, ">");
			if (pszToken)
			{
				vResult.z=(float)atof(pszToken);
			}
		}
	}

	return vResult;
}

/************************************************************************/
// Updates a vector property
bool CObjectImporter::UpdateVectorProperty(CVectorProp *pVectorProp, const char *pszSection)
{
	if (!pVectorProp)
	{
		return false;
	}

	GetPrivateProfileString(pszSection, pVectorProp->GetName(), "", g_szValue, LTARRAYSIZE(g_szValue), m_sFilename);

	int nLength=strlen(g_szValue);
	if (nLength == 0)
	{
		return false;
	}

	LTVector vVector=ParseVector(g_szValue);
	pVectorProp->SetVector(vVector.x, vVector.y, vVector.z);

	return true;
}

/************************************************************************/
// Updates a color property
bool CObjectImporter::UpdateColorProperty(CColorProp *pColorProp, const char *pszSection)
{
	if (!pColorProp)
	{
		return false;
	}

	GetPrivateProfileString(pszSection, pColorProp->GetName(), "", g_szValue, LTARRAYSIZE(g_szValue), m_sFilename);

	int nLength=strlen(g_szValue);
	if (nLength == 0)
	{
		return false;
	}

	LTVector vColor=ParseVector(g_szValue);
	pColorProp->SetVector(vColor.x, vColor.y, vColor.z);

	return true;
}

/************************************************************************/
// Updates a rotation property
bool CObjectImporter::UpdateRotationProperty(CRotationProp *pRotationProp, const char *pszSection)
{
	if (!pRotationProp)
	{
		return false;
	}

	GetPrivateProfileString(pszSection, pRotationProp->GetName(), "", g_szValue, LTARRAYSIZE(g_szValue), m_sFilename);

	int nLength=strlen(g_szValue);
	if (nLength == 0)
	{
		return false;
	}

	LTVector vRotation=ParseVector(g_szValue);
	pRotationProp->SetEulerAngles(vRotation);

	return true;
}





























/************************************************************************/
// Updates the properties of the object from the section of the file
bool CObjectImporter::UpdateObjectProperties(CWorldNode *pObject, const char *pszSection)
{
	CPropList *pPropList=pObject->GetPropertyList();
	if (!pPropList)
	{
		return false;
	}

	for (uint32 i=0; i < pPropList->GetSize(); i++)
	{
		CBaseProp *pProp=pPropList->GetAt(i);

		switch (pProp->GetType())
		{
		case LT_PT_STRING:
			{
				UpdateStringProperty((CStringProp *)pProp, pszSection);
				break;
			}
		case LT_PT_VECTOR:
			{
				UpdateVectorProperty((CVectorProp *)pProp, pszSection);
				break;
			}
		case LT_PT_COLOR:
			{
				UpdateColorProperty((CColorProp *)pProp, pszSection);
				break;
			}
		case LT_PT_REAL:
		case LT_PT_LONGINT:
			{
				UpdateRealProperty((CRealProp *)pProp, pszSection);
				break;
			}
		case LT_PT_BOOL:
			{
				UpdateBoolProperty((CBoolProp *)pProp, pszSection);
				break;
			}
		case LT_PT_ROTATION:
			{
				UpdateRotationProperty((CRotationProp *)pProp, pszSection);
				break;
			}
		case LT_PT_COMMAND:
			{
				UpdateCommandProperty((CCommandProp *)pProp, pszSection);
				break;
			}
		default:
			{
#line 348
				ASSERT(false);
				break;
			}
		}
	}

	return true;
}

/************************************************************************/
// Updates the properties of the objects that are in the level
void CObjectImporter::UpdateObjects(CRegionDoc *pDoc)
{
	CEditRegion		*pRegion=pDoc->GetRegion();
	CBaseEditObj	*objects[MAX_OBJECTS];
	PreActionList	actionList;
	int				i;

	// Setup the undo for all the objects that are going to be changed
	for (i=0; i < m_tagArray.GetSize(); i++)
	{
		const char *pszTag=m_tagArray[i];

		CString sName, sType;
		if (!ParseNameAndType(pszTag, sName, sType))
		{
			continue;
		}

		int nNumObjects=pRegion->FindObjectsByName(sName, false, objects, MAX_OBJECTS);
		for (int nCurrObject=0; nCurrObject < nNumObjects; nCurrObject++)
		{
			actionList.push_back(new CPreAction(ACTION_MODIFYNODE, objects[nCurrObject]));
		}
	}

	pDoc->Modify(&actionList, TRUE);

	// Update the objects
	for (i=0; i < m_tagArray.GetSize(); i++)
	{
		const char *pszTag=m_tagArray[i];

		CString sName, sType;
		if (!ParseNameAndType(pszTag, sName, sType))
		{
			CString sMessage;
			sMessage.Format("Unable to determine the name and type for the object '%s', this should be of the format of <name>___<type>", pszTag);
			::MessageBox(AfxGetMainWnd()->GetSafeHwnd(), sMessage, "Unable to Import Object", MB_ICONEXCLAMATION);
			continue;
		}

		int nNumObjects=pRegion->FindObjectsByName(sName, false, objects, MAX_OBJECTS);
		if (nNumObjects == 0)
		{
			CString sMessage;
			sMessage.Format("Object %s (%s) was not found in the level and therefore will not be modified", sName, sType);
			continue;
		}

		for (int nCurrObject=0; nCurrObject < nNumObjects; nCurrObject++)
		{
			// Make sure that the object is of the same class
			if (LTStrICmp(objects[nCurrObject]->GetClassName(), sType) != 0)
			{
				CString sMessage;
				sMessage.Format("Object %s (%s) has class type collision with %s.  Would you like to skip this object?", objects[nCurrObject]->GetName(), objects[nCurrObject]->GetClassName(), sType);
				if (::MessageBox(AfxGetMainWnd()->GetSafeHwnd(), sMessage, "Warning", MB_YESNO | MB_ICONEXCLAMATION) == IDYES)
				{
					continue;
				}
			}

			UpdateObjectProperties(objects[nCurrObject], pszTag);
		}
	}
}

void CObjectImporter::AddObjects(CRegionDoc *pDoc)
{
	CEditRegion		*pRegion=pDoc->GetRegion();
	CBaseEditObj	*objects[MAX_OBJECTS];
	PreActionList	actionList;
	int				i;

	for (i=0; i < m_tagArray.GetSize(); i++)
	{
		const char *pszTag=m_tagArray[i];

		CString sName, sType;
		if (!ParseNameAndType(pszTag, sName, sType))
		{
			CString sMessage;
			sMessage.Format("Unable to determine the name and type for the object '%s', this should be of the format of <name>___<type>", pszTag);
			::MessageBox(AfxGetMainWnd()->GetSafeHwnd(), sMessage, "Unable to Import Object", MB_ICONEXCLAMATION);
			continue;
		}

		// Don't add an object that is already in the level
		int nNumObjects=pRegion->FindObjectsByName(sName, true, objects, MAX_OBJECTS);
		if (nNumObjects > 0)
		{
			CString sMessage;
			sMessage.Format("Object %s (%s) was already found in the level and therefore could not be added", sName, sType);
			continue;
		}

		CBaseEditObj *pObject=pDoc->AddObject(sType, pRegion->GetMarker());
		if (!pObject)
		{
			AfxMessageBox("Unable to create object of class " + sType);
			continue;
		}

		pObject->SetName(sName);
		UpdateObjectProperties(pObject, pszTag);

		pDoc->BindNode(pObject, pRegion->GetActiveParentNode());
		pDoc->SelectNode(pObject, FALSE);

		actionList.push_back(new CPreAction(ACTION_ADDEDNODE, pObject));
	}

	pDoc->Modify(&actionList, TRUE);
}

/************************************************************************/
// Imports the objects that were found in the file
bool CObjectImporter::ImportObjects(CRegionDoc *pDoc, bool bUpdateOnly)
{
	if (!bUpdateOnly)
	{
		// Ask the user if they want to replace the existing objects or create new ones
		CImportObjectDlg objectDlg;
		if (objectDlg.DoModal() == IDOK)
		{
			bUpdateOnly=(objectDlg.m_nUpdateRadio == 0);
		}
		else
		{
			return true;
		}
	}

	if (bUpdateOnly)
	{
		UpdateObjects(pDoc);
	}
	else
	{
		AddObjects(pDoc);
	}

	// Update the properties dialog
	pDoc->SetupPropertiesDlg(false);
	pDoc->UpdateSelectionBox();

	return true;
}

/************************************************************************/
// Imports the objects of the file into the document
bool CObjectImporter::Import(CRegionDoc *pDoc, const char *pszFilename, bool bUpdateOnly)
{
	// Remove all of the tags
	m_tagArray.RemoveAll();	

	m_sFilename=pszFilename;

	// Get the names of all the sections
	const uint32 knBufferSize = 256 * 1024;
	char *pBuffer=new char[knBufferSize];

	GetPrivateProfileSectionNames(pBuffer, knBufferSize, pszFilename);

	char *pszCurr=pBuffer;
	while (*pszCurr != '\0')
	{
		m_tagArray.Add(pszCurr);
		pszCurr+=strlen(pszCurr) + 1;
	}

	delete [] pBuffer;

	return ImportObjects(pDoc, bUpdateOnly);
}
