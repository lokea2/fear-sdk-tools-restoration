// ObjRefHtml.cpp : writes the object reference, a set of HTML pages that describes the classes of the game.
//

#include "bdefs.h"
#include "dedit.h"
#include "mainfrm.h"
#include "editprojectmgr.h"
#include "classbind.h"
#include "objrefhtml.h"

#include <algorithm>

CObjRefHtml* CObjRefHtml::m_pSingleton = NULL;

CObjRefHtml g_ObjRefHtml;





















CObjRefHtml::CObjRefHtml()
{
	LTASSERT(m_pSingleton == NULL, "CObjRefHtml::CObjRefHtml - Multiple Instances");

	m_pSingleton = this;

	if(!LoadTemplate(IDR_HTML_OBJREF_ALL, m_sAllTemplate))
		LTERROR("Failed to load 'IDR_HTML_OBJREF_ALL' HTML template");

	if(!LoadTemplate(IDR_HTML_OBJREF_OBJECT, m_sObjectTemplate))
		LTERROR("Failed to load 'IDR_HTML_OBJREF_OBJECT' HTML template");

	if(!LoadTemplate(IDR_HTML_OBJREF_SINGLE, m_sSingleTemplate))
		LTERROR("Failed to load 'IDR_HTML_OBJREF_SINGLE' HTML template");

	if(!LoadTemplate(IDR_HTML_OBJREF_TOC, m_sTOCTemplate))
		LTERROR("Failed to load 'IDR_HTML_OBJREF_TOC' HTML template");

	if(!LoadTemplate(IDR_HTML_OBJREF_TOC_ITEM, m_sTOCItemTemplate))
		LTERROR("Failed to load 'IDR_HTML_OBJREF_TOC_ITEM' HTML template");

	if(!LoadTemplate(IDR_HTML_OBJREF_MESSAGE, m_sMessageTemplate))
		LTERROR("Failed to load 'IDR_HTML_OBJREF_MESSAGE' HTML template");

	if(!LoadTemplate(IDR_HTML_OBJREF_PROPERTY, m_sPropertyTemplate))
		LTERROR("Failed to load 'IDR_HTML_OBJREF_PROPERTY' HTML template");

	if(!LoadTemplate(IDR_HTML_CONTENTS, m_sContentsTemplate))
		LTERROR("Failed to load 'IDR_HTML_CONTENTS' HTML template");

	if(!LoadTemplate(IDR_HTML_CONTENTS_ITEM, m_sContentsItemTemplate))
		LTERROR("Failed to load 'IDR_HTML_CONTENTS_ITEM' HTML template");

	if(!LoadTemplate(IDR_HTML_INDEX, m_sIndexTemplate))
		LTERROR("Failed to load 'IDR_HTML_INDEX' HTML template");

	if(!LoadTemplate(IDR_HTML_INDEX_ITEM, m_sIndexItemTemplate))
		LTERROR("Failed to load 'IDR_HTML_INDEX_ITEM' HTML template");

	if(!LoadTemplate(IDR_HTML_PROJECT, m_sProjectTemplate))
		LTERROR("Failed to load 'IDR_HTML_PROJECT' HTML template");
}

// The name of the file for an object
bool CObjRefHtml::GetObjectFilename(const char* pszName, CString& sFilename) const
{
	sFilename = pszName;
	sFilename += ".htm";
	return true;
}

bool CObjRefHtml::GetTocFilename(CString& sFilename) const
{
	sFilename = m_sDirectory;
	sFilename += "objref.toc.htm";
	return true;
}

bool CObjRefHtml::LoadTemplate(WORD nResourceID, CString& sTemplate)
{
	HRSRC hResource = FindResource(GetModuleHandle(NULL), MAKEINTRESOURCE(nResourceID), RT_HTML);
	if(!hResource)
		return false;

	HGLOBAL hMem = LoadResource(GetModuleHandle(NULL), hResource);
	if(!hMem)
		return false;

	const char* pszData = (const char*)LockResource(hMem);
	if(!pszData)
		return false;

	sTemplate.SetString(pszData, SizeofResource(GetModuleHandle(NULL), hResource));
	return true;
}

bool CObjRefHtml::Generate(const char* pszProject)
{
	char szPath[1024];
	GetModuleFileName(NULL, szPath, 1024);

	// Take the directory of the editor, and the kind of slash that is used in it
	char* pszSlash = _tcsrchr(szPath, '\\');
	if(!pszSlash)
		pszSlash = _tcsrchr(szPath, '/');
	if(pszSlash)
		pszSlash[1] = '\0';

	char szSlash[2] = { 0, 0 };
	szSlash[0] = *pszSlash;

	CString sProject(pszProject);
	int nDot = sProject.ReverseFind('.');
	if(nDot != -1)
		sProject.Delete(nDot, sProject.GetLength());

	m_sDirectory = szPath;
	m_sDirectory += sProject;
	m_sDirectory += " Object Reference";
	m_sDirectory += szSlash;
	CreateDirectory(m_sDirectory, NULL);

	CString sConfigFile(m_sDirectory);
	sConfigFile += "config.ini";

	// Find the game module
	char szModule[1024];
	HMODULE hModule = LoadLibrary("GameServer.dll");
	GetModuleFileName(hModule, szModule, 1024);
	FreeLibrary(hModule);

	HANDLE hFile = CreateFile(szModule, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return false;

	FILETIME ModuleTime;
	GetFileTime(hFile, NULL, NULL, &ModuleTime);
	CloseHandle(hFile);

	// There is nothing to do if the pages were made from the same module
	FILETIME BuildTime;
	if(!GetPrivateProfileStruct("Build", "LastWriteTime", &BuildTime, sizeof(BuildTime), sConfigFile) || (CompareFileTime(&BuildTime, &ModuleTime) != 0))
	{
		GetMainFrame()->GetStatusBar()->SetPaneText(0, "Generating object reference files...");

		// Remove the old pages
		CFileFind Finder;
		BOOL bFound = Finder.FindFile(m_sDirectory + "*.*");
		while(bFound)
		{
			bFound = Finder.FindNextFile();
			if(!Finder.IsDirectory())
				DeleteFile(Finder.GetFilePath());
		}
		Finder.Close();

		if(!WriteTOC())
			return false;
		if(!WriteObjectList())
			return false;
		if(!WriteContents())
			return false;
		if(!WriteIndex())
			return false;
		if(!WriteProject())
			return false;

		CString sProjectFile(m_sDirectory);
		sProjectFile += "objref.hhp";
		sProjectFile.Insert(0, '"');
		sProjectFile += '"';
		ShellExecute(AfxGetMainWnd()->GetSafeHwnd(), NULL, "hhc.exe", sProjectFile, szPath, SW_HIDE);

		WritePrivateProfileStruct("Build", "LastWriteTime", &ModuleTime, sizeof(ModuleTime), sConfigFile);
	}

	return true;
}

bool CObjRefHtml::WriteTOC()
{
	CString sPage(m_sTOCTemplate);
	CString sItems;

	CEditProjectMgr* pProject = GetProject();
	if(!pProject)
		return false;

	uint32 nNumClasses = cb_GetNumClassDefs(pProject->m_hModule);
	ClassDef** ppClasses = cb_GetClassDefs(pProject->m_hModule);

	TClassList Classes;
	for(uint32 nClass = 0; nClass < nNumClasses; nClass++)
	{
		Classes.push_back(CObjRefClass(ppClasses[nClass]));
	}
	std::sort(Classes.begin(), Classes.end());

	ICommandClassDef* pCommandClasses = cb_GetCommandClassDefs(pProject->m_hModule);
	uint32 nNumCommandClasses = cb_GetNumCommandClassDefs(pProject->m_hModule);

	TItemList Items;
	if(pCommandClasses)
	{
		for(uint32 nCurr = 0; nCurr < nNumCommandClasses; nCurr++)
		{
			CString sItem(m_sTOCItemTemplate);
			TClassList::iterator itClass = std::lower_bound(Classes.begin(), Classes.end(), pCommandClasses[nCurr].m_pszName);
			if((itClass == Classes.end()) || !LTStrIEquals(itClass->m_pClass->m_ClassName, pCommandClasses[nCurr].m_pszName) || (itClass->m_pClass->m_ClassFlags & CF_HIDDEN))
				continue;

			sItem.Replace("<%OBJECTDESCRIPTION%>", itClass->GetDescription());
			sItem.Replace("<%OBJECTNAME%>", pCommandClasses[nCurr].m_pszName);

			CString sURL;
			GetObjectFilename(pCommandClasses[nCurr].m_pszName, sURL);
			sItem.Replace("<%OBJECTHREF%>", sURL);

			Items.push_back(CObjRefItem(pCommandClasses[nCurr].m_pszName, sItem));
		}
	}
	std::sort(Items.begin(), Items.end());

	for(uint32 nItem = 0; nItem < Items.size(); nItem++)
	{
		sItems += Items[nItem].GetText();
	}
	sPage.Replace("<%COMMANDOBJECTLIST%>", sItems);

	CString sFilename(m_sDirectory);
	sFilename += "objref.toc.htm";

	FILE* pFile = fopen(sFilename, "wb");
	if(!pFile)
		return false;

	fwrite((const char*)sPage, 1, sPage.GetLength(), pFile);
	fclose(pFile);

	return true;
}

bool CObjRefHtml::WriteObjectList()
{
	CString sPage(m_sAllTemplate);
	CString sItems;

	CEditProjectMgr* pProject = GetProject();
	if(!pProject)
		return false;

	uint32 nNumClasses = cb_GetNumClassDefs(pProject->m_hModule);
	ClassDef** ppClasses = cb_GetClassDefs(pProject->m_hModule);

	TClassList Classes;
	for(uint32 nClass = 0; nClass < nNumClasses; nClass++)
	{
		Classes.push_back(CObjRefClass(ppClasses[nClass]));
	}
	std::sort(Classes.begin(), Classes.end());

	ICommandClassDef* pCommandClasses = cb_GetCommandClassDefs(pProject->m_hModule);
	uint32 nNumCommandClasses = cb_GetNumCommandClassDefs(pProject->m_hModule);

	TItemList Items;
	if(pCommandClasses && (nNumCommandClasses > 0))
	{
		for(uint32 nCurr = 0; nCurr < nNumCommandClasses; nCurr++)
		{
			CString sObject(m_sSingleTemplate);
			TClassList::iterator itClass = std::lower_bound(Classes.begin(), Classes.end(), pCommandClasses[nCurr].m_pszName);
			if((itClass != Classes.end()) && LTStrIEquals(itClass->m_pClass->m_ClassName, pCommandClasses[nCurr].m_pszName))
				sObject.Replace("<%OBJECTDESCRIPTION%>", itClass->GetDescription());
			else
				sObject.Replace("<%OBJECTDESCRIPTION%>", "<I>No Description Found</I>");

			if(itClass->m_pClass->m_ClassFlags & CF_HIDDEN)
				continue;

			sObject.Replace("<%OBJECTNAME%>", pCommandClasses[nCurr].m_pszName);

			TMessageList Messages;
			GetMessages(pProject, pCommandClasses, nNumCommandClasses, nCurr, Messages);

			CString sMessages;
			for(uint32 nMessage = 0; nMessage < Messages.size(); nMessage++)
			{
				CString sMessage(m_sMessageTemplate);

				CString sSyntax(Messages[nMessage].GetSyntax());
				sSyntax.Replace("<", "&lt;");
				sSyntax.Replace(">", "&gt;");
				sSyntax.Replace("\"", "&quot;");

				sMessage.Replace("<%MESSAGE%>", sSyntax);
				sMessage.Replace("<%DESCRIPTION%>", Messages[nMessage].GetDescription());
				sMessage.Replace("<%EXAMPLE%>", Messages[nMessage].GetExample());
				sMessages += sMessage;
			}
			sObject.Replace("<%MESSAGES%>", sMessages);

			TPropertyList Properties;
			if((itClass != Classes.end()) && LTStrIEquals(itClass->m_pClass->m_ClassName, pCommandClasses[nCurr].m_pszName))
				GetProperties(itClass->m_pClass, Properties);

			CString sProperties;
			for(uint32 nProp = 0; nProp < Properties.size(); nProp++)
			{
				if(Properties[nProp].IsHidden())
					continue;

				CString sProperty(m_sPropertyTemplate);
				sProperty.Replace("<%PROPERTY%>", Properties[nProp].GetName());
				sProperty.Replace("<%TYPE%>", Properties[nProp].GetTypeAsString());
				sProperty.Replace("<%DESCRIPTION%>", Properties[nProp].GetDescription());
				sProperty.Replace("<%DEFAULT%>", Properties[nProp].GetDefaultAsString());
				sProperties += sProperty;
			}
			sObject.Replace("<%PROPERTIES%>", sProperties);

			Items.push_back(CObjRefItem(pCommandClasses[nCurr].m_pszName, sObject));
		}
	}
	std::sort(Items.begin(), Items.end());

	for(uint32 nItem = 0; nItem < Items.size(); nItem++)
	{
		sItems += Items[nItem].GetText();
		sItems += "<BR><BR><BR>";

		WriteObject(Items[nItem].GetName(), Items[nItem].GetText());
	}
	sPage.Replace("<%OBJECTLIST%>", sItems);

	CString sFilename(m_sDirectory);
	sFilename += "objref.list.htm";

	FILE* pFile = fopen(sFilename, "wb");
	if(!pFile)
		return false;

	fwrite((const char*)sPage, 1, sPage.GetLength(), pFile);
	fclose(pFile);

	return true;
}

bool CObjRefHtml::WriteContents()
{
	CString sPage(m_sContentsTemplate);
	CString sItems;

	CEditProjectMgr* pProject = GetProject();
	if(!pProject)
		return false;

	uint32 nNumClasses = cb_GetNumClassDefs(pProject->m_hModule);
	ClassDef** ppClasses = cb_GetClassDefs(pProject->m_hModule);

	TClassList Classes;
	for(uint32 nClass = 0; nClass < nNumClasses; nClass++)
	{
		Classes.push_back(CObjRefClass(ppClasses[nClass]));
	}
	std::sort(Classes.begin(), Classes.end());

	ICommandClassDef* pCommandClasses = cb_GetCommandClassDefs(pProject->m_hModule);
	uint32 nNumCommandClasses = cb_GetNumCommandClassDefs(pProject->m_hModule);

	TItemList Items;
	if(pCommandClasses)
	{
		for(uint32 nCurr = 0; nCurr < nNumCommandClasses; nCurr++)
		{
			CString sItem(m_sContentsItemTemplate);
			TClassList::iterator itClass = std::lower_bound(Classes.begin(), Classes.end(), pCommandClasses[nCurr].m_pszName);
			if((itClass == Classes.end()) || !LTStrIEquals(itClass->m_pClass->m_ClassName, pCommandClasses[nCurr].m_pszName) || (itClass->m_pClass->m_ClassFlags & CF_HIDDEN))
				continue;

			CString sURL;
			GetObjectFilename(pCommandClasses[nCurr].m_pszName, sURL);

			sItem.Replace("<%NAME%>", pCommandClasses[nCurr].m_pszName);
			sItem.Replace("<%URL%>", sURL);
			sItem.Replace("<%IMAGE%>", "0");

			Items.push_back(CObjRefItem(pCommandClasses[nCurr].m_pszName, sItem));
		}
	}
	std::sort(Items.begin(), Items.end());

	for(uint32 nItem = 0; nItem < Items.size(); nItem++)
	{
		sItems += Items[nItem].GetText();
	}
	sPage.Replace("<%CONTENTS%>", sItems);

	CString sFilename(m_sDirectory);
	sFilename += "objref.hhc";

	FILE* pFile = fopen(sFilename, "wb");
	if(!pFile)
		return false;

	fwrite((const char*)sPage, 1, sPage.GetLength(), pFile);
	fclose(pFile);

	return true;
}

bool CObjRefHtml::WriteIndex()
{
	CString sPage(m_sIndexTemplate);
	CString sItems;

	CEditProjectMgr* pProject = GetProject();
	if(!pProject)
		return false;

	uint32 nNumClasses = cb_GetNumClassDefs(pProject->m_hModule);
	ClassDef** ppClasses = cb_GetClassDefs(pProject->m_hModule);

	TClassList Classes;
	for(uint32 nClass = 0; nClass < nNumClasses; nClass++)
	{
		Classes.push_back(CObjRefClass(ppClasses[nClass]));
	}
	std::sort(Classes.begin(), Classes.end());

	ICommandClassDef* pCommandClasses = cb_GetCommandClassDefs(pProject->m_hModule);
	uint32 nNumCommandClasses = cb_GetNumCommandClassDefs(pProject->m_hModule);

	TItemList Items;
	if(pCommandClasses)
	{
		for(uint32 nCurr = 0; nCurr < nNumCommandClasses; nCurr++)
		{
			CString sItem(m_sIndexItemTemplate);
			TClassList::iterator itClass = std::lower_bound(Classes.begin(), Classes.end(), pCommandClasses[nCurr].m_pszName);
			if((itClass == Classes.end()) || !LTStrIEquals(itClass->m_pClass->m_ClassName, pCommandClasses[nCurr].m_pszName) || (itClass->m_pClass->m_ClassFlags & CF_HIDDEN))
				continue;

			CString sURL;
			GetObjectFilename(pCommandClasses[nCurr].m_pszName, sURL);

			sItem.Replace("<%NAME%>", pCommandClasses[nCurr].m_pszName);
			sItem.Replace("<%URL%>", sURL);

			Items.push_back(CObjRefItem(pCommandClasses[nCurr].m_pszName, sItem));
		}
	}
	std::sort(Items.begin(), Items.end());

	for(uint32 nItem = 0; nItem < Items.size(); nItem++)
	{
		sItems += Items[nItem].GetText();
	}
	sPage.Replace("<%INDEX%>", sItems);

	CString sFilename(m_sDirectory);
	sFilename += "objref.hhk";

	FILE* pFile = fopen(sFilename, "wb");
	if(!pFile)
		return false;

	fwrite((const char*)sPage, 1, sPage.GetLength(), pFile);
	fclose(pFile);

	return true;
}

// Adds the name of a flag to a list
#define ADD_FLAG_NAME(name) \
{ \
	if(sFlags.IsEmpty()) \
	{ \
		sFlags += name; \
	} \
	else \
	{ \
		sFlags += " "; \
		sFlags += name; \
	} \
}














CString CObjRefProperty::GetTypeAsString() const
{
	LTASSERT(m_pProp, "Invalid property pointer");
	if(!m_pProp)
		return "Unknown";
	CString sType;
	switch(m_pProp->m_PropType)
	{
	case LT_PT_STRING:		sType = "String";	break;
	case LT_PT_VECTOR:		sType = "Vector";	break;
	case LT_PT_COLOR:		sType = "Color";	break;
	case LT_PT_REAL:		sType = "Float";	break;
	case LT_PT_BOOL:		sType = "Boolean";	break;
	case LT_PT_LONGINT:		sType = "Integer";	break;
	case LT_PT_ROTATION:		sType = "Rotation";	break;
	case LT_PT_COMMAND:		sType = "Command";	break;
	case LT_PT_STRINGID:		sType = "String Id";	break;
	default:				return "Unknown";
	}
	CString sFlags;
	if(m_pProp->m_PropFlags & PF_RADIUS)
		ADD_FLAG_NAME("Radius")

	if(m_pProp->m_PropFlags & PF_DIMS)
		ADD_FLAG_NAME("Dims")

	if(m_pProp->m_PropFlags & PF_CONEFOV)
		ADD_FLAG_NAME("FOV")

	if(m_pProp->m_PropFlags & PF_LOCALDIMS)
		ADD_FLAG_NAME("LocalDims")

	if(m_pProp->m_PropFlags & PF_GROUPOWNER)
		ADD_FLAG_NAME("GroupOwner")

	if(m_pProp->m_PropFlags & PF_FILENAME)
		ADD_FLAG_NAME("Filename")

	if(m_pProp->m_PropFlags & PF_STATICLIST)
		ADD_FLAG_NAME("StaticList")

	if(m_pProp->m_PropFlags & PF_DYNAMICLIST)
		ADD_FLAG_NAME("DynamicList")

	if(m_pProp->m_PropFlags & PF_DISTANCE)
		ADD_FLAG_NAME("Distance")

	if(m_pProp->m_PropFlags & PF_MODEL)
		ADD_FLAG_NAME("Model")

	if(!sFlags.IsEmpty())
	{
		sType += " (";
		sType += sFlags;
		sType += ")";
	}
	return sType;
}

















CString CObjRefProperty::GetDefaultAsString() const
{
	LTASSERT(m_pProp, "Invalid property pointer");
	if(!m_pProp)
		return "";

	CString sDefault("Unknown");
	switch(m_pProp->m_PropType)
	{
	case LT_PT_STRING:
	case LT_PT_COMMAND:
	case LT_PT_STRINGID:
		sDefault = m_pProp->m_DefaultValueString;
		break;
	case LT_PT_VECTOR:
	case LT_PT_COLOR:
	case LT_PT_ROTATION:
		sDefault.Format("%f, %f, %f", m_pProp->m_DefaultValueVector.x, m_pProp->m_DefaultValueVector.y, m_pProp->m_DefaultValueVector.z);
		break;
	case LT_PT_REAL:
	case LT_PT_BOOL:
	case LT_PT_LONGINT:
		sDefault.Format("%f", m_pProp->m_DefaultValueFloat);
		break;
	}

	return sDefault;
}

bool CObjRefHtml::WriteObject(const char* pszName, const char* pszText)
{
	CString sPage(m_sObjectTemplate);
	sPage.Replace("<%OBJECTNAME%>", pszName);
	sPage.Replace("<%SINGLEOBJECT%>", pszText);

	CString sFilename(m_sDirectory);
	sFilename += pszName;
	sFilename += ".htm";

	FILE* pFile = fopen(sFilename, "wb");
	if(!pFile)
		return false;

	fwrite((const char*)sPage, 1, sPage.GetLength(), pFile);
	fclose(pFile);

	return true;
}

bool CObjRefHtml::GetMessages(CEditProjectMgr* pProject, ICommandClassDef* pClasses, uint32 nNumClasses, uint32 nClass, TMessageList& Messages)
{
	// The messages of the parent come first
	for(uint32 nParent = 0; nParent < nNumClasses; nParent++)
	{
		if(LTStrIEquals(pClasses[nClass].m_pszParent, pClasses[nParent].m_pszName))
		{
			GetMessages(pProject, pClasses, nNumClasses, nParent, Messages);
			break;
		}
	}

	ICommandMessageDef* pMessages = cb_GetClassMessages(pProject->m_hModule, pClasses[nClass].m_pszName);
	uint32 nNumMessages = cb_GetNumClassMessages(pProject->m_hModule, pClasses[nClass].m_pszName);

	for(uint32 nMessage = 1; nMessage < nNumMessages; nMessage++)
	{
		// A class can replace the messages of its parent
		TMessageList::iterator itMessage = std::find(Messages.begin(), Messages.end(), pMessages[nMessage].m_pszName);
		if(itMessage == Messages.end())
			Messages.push_back(CObjRefMessage(pMessages[nMessage].m_pszName, pMessages[nMessage].m_pszSyntax, pMessages[nMessage].m_pszDescription, pMessages[nMessage].m_pszExample));
		else
			*itMessage = CObjRefMessage(pMessages[nMessage].m_pszName, pMessages[nMessage].m_pszSyntax, pMessages[nMessage].m_pszDescription, pMessages[nMessage].m_pszExample);
	}

	return true;
}

bool CObjRefHtml::GetProperties(ClassDef* pClass, TPropertyList& Properties)
{
	if(!pClass)
		return true;

	// Collect the properties that are not known yet
	TPropertyList NewProperties;
	for(uint32 nProp = 0; nProp < pClass->m_nProps; nProp++)
	{
		TPropertyList::iterator itProperty = std::find(Properties.begin(), Properties.end(), pClass->m_Props[nProp].m_PropName);
		if(itProperty == Properties.end())
			NewProperties.push_back(CObjRefProperty(&pClass->m_Props[nProp]));
	}

	// The properties of the parents come first
	Properties.insert(Properties.begin(), NewProperties.begin(), NewProperties.end());
	NewProperties.clear();

	return GetProperties(pClass->m_ParentClass, Properties);
}

bool CObjRefHtml::WriteProject()
{
	CString sPage(m_sProjectTemplate);
	CString sItems;

	CEditProjectMgr* pProject = GetProject();
	if(!pProject)
		return false;

	uint32 nNumClasses = cb_GetNumClassDefs(pProject->m_hModule);
	ClassDef** ppClasses = cb_GetClassDefs(pProject->m_hModule);

	TClassList Classes;
	for(uint32 nClass = 0; nClass < nNumClasses; nClass++)
	{
		Classes.push_back(CObjRefClass(ppClasses[nClass]));
	}
	std::sort(Classes.begin(), Classes.end());

	ICommandClassDef* pCommandClasses = cb_GetCommandClassDefs(pProject->m_hModule);
	uint32 nNumCommandClasses = cb_GetNumCommandClassDefs(pProject->m_hModule);

	TItemList Items;
	if(pCommandClasses)
	{
		for(uint32 nCurr = 0; nCurr < nNumCommandClasses; nCurr++)
		{
			TClassList::iterator itClass = std::lower_bound(Classes.begin(), Classes.end(), pCommandClasses[nCurr].m_pszName);
			if((itClass == Classes.end()) || !LTStrIEquals(itClass->m_pClass->m_ClassName, pCommandClasses[nCurr].m_pszName) || (itClass->m_pClass->m_ClassFlags & CF_HIDDEN))
				continue;

			CString sFile;
			GetObjectFilename(pCommandClasses[nCurr].m_pszName, sFile);
			sFile += "\r\n";

			Items.push_back(CObjRefItem(pCommandClasses[nCurr].m_pszName, sFile));
		}
	}
	std::sort(Items.begin(), Items.end());

	for(uint32 nItem = 0; nItem < Items.size(); nItem++)
	{
		sItems += Items[nItem].GetText();
	}
	sPage.Replace("<%FILELIST%>", sItems);

	CString sFilename(m_sDirectory);
	sFilename += "objref.hhp";

	FILE* pFile = fopen(sFilename, "wb");
	if(!pFile)
		return false;

	fwrite((const char*)sPage, 1, sPage.GetLength(), pFile);
	fclose(pFile);

	return true;
}
