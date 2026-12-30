//------------------------------------------------------------------
// MPActiveScriptSite.h
//
// Runs scripts with the engines that Windows has (VBScript, JScript...). Objects of the application can be made known to
// the script, and functions of the script can be called from the application.
// (The names of the class, of GetLanguageFromExtension and of InvokeHelperV are the authors', the others are ours)
//------------------------------------------------------------------
#ifndef __MPACTIVESCRIPTSITE_H__
#define __MPACTIVESCRIPTSITE_H__

#include <activscp.h>
#include <vector>

class CMPActiveScriptSite : public CCmdTarget
{
	DECLARE_DYNAMIC(CMPActiveScriptSite)

public:

	//the functions of the script: name and number of parameters
	typedef std::vector< std::pair<CString, int> > TMethodList;

	CMPActiveScriptSite();
	virtual ~CMPActiveScriptSite();

	//what the script tells
	virtual HRESULT	OnScriptTerminate()		{ return S_OK; }
	virtual HRESULT	OnStateChange()			{ return S_OK; }
	virtual HRESULT	OnScriptError()			{ return S_OK; }
	virtual HRESULT	OnEnterScript()			{ return S_OK; }
	virtual HRESULT	OnLeaveScript()			{ return S_OK; }

	//the engine, found by the extension of the script or by its class
	virtual bool	CreateScriptEngineFromFile(LPCTSTR szScriptFile);
	virtual bool	CreateScriptEngine(const CLSID& clsid);
	virtual void	DestroyScriptEngine();

	virtual bool	ParseScriptText(LPCOLESTR szScript);
	virtual bool	ParseScriptFile(LPCTSTR szScriptFile);

	//what the script knows of the application
	virtual bool	AddNamedItem(LPCOLESTR szName, CCmdTarget* pItem, DWORD nFlags);
	virtual bool	SetScriptState(SCRIPTSTATE eState);
	virtual bool	AddTypeLib(REFGUID guidTypeLib, DWORD nMajor, DWORD nMinor, DWORD nFlags);

	//calls functions of the script
	virtual bool __cdecl InvokeHelper(DISPID dwDispID, WORD wFlags, VARTYPE vtRet, void* pvRet, const char* pbParamInfo, ...);
	virtual bool __cdecl InvokeHelperName(LPOLESTR szName, WORD wFlags, VARTYPE vtRet, void* pvRet, const char* pbParamInfo, ...);
	virtual bool	InvokeHelperV(DISPID dwDispID, WORD wFlags, VARTYPE vtRet, void* pvRet, const char* pbParamInfo, va_list argList);
	virtual bool	InvokeHelperNameV(LPOLESTR szName, WORD wFlags, VARTYPE vtRet, void* pvRet, const char* pbParamInfo, va_list argList);

	//the functions of the script
	virtual bool	GetMethods(TMethodList& MethodList);

	//the engine for a kind of files, from the registry
	bool			GetLanguageFromExtension(LPCTSTR szScriptFile, CString& sLanguage);
	bool			GetClassFromExtension(LPCTSTR szScriptFile, CLSID& clsid);

protected:

	//an object that the script knows by a name. Sorted by the name
	struct SNamedItem
	{
		SNamedItem(LPCOLESTR szName, CCmdTarget* pItem) : m_sName(szName), m_pItem(pItem)	{}

		bool operator<(LPCOLESTR szName) const	{ return m_sName.Compare(szName) < 0; }

		CStringW	m_sName;
		CCmdTarget*	m_pItem;
	};
	typedef std::vector<SNamedItem> TNamedItemList;

	IActiveScript*		m_pActiveScript;
	IActiveScriptParse*	m_pActiveScriptParse;
	TNamedItemList		m_NamedItemList;

	DECLARE_INTERFACE_MAP()

	BEGIN_INTERFACE_PART(ActiveScriptSite, IActiveScriptSite)
		STDMETHOD(GetLCID)(LCID* pLCID);
		STDMETHOD(GetItemInfo)(LPCOLESTR pstrName, DWORD dwReturnMask, IUnknown** ppiunkItem, ITypeInfo** ppti);
		STDMETHOD(GetDocVersionString)(BSTR* pbstrVersion);
		STDMETHOD(OnScriptTerminate)(const VARIANT* pvarResult, const EXCEPINFO* pExcepInfo);
		STDMETHOD(OnStateChange)(SCRIPTSTATE eState);
		STDMETHOD(OnScriptError)(IActiveScriptError* pScriptError);
		STDMETHOD(OnEnterScript)();
		STDMETHOD(OnLeaveScript)();
	END_INTERFACE_PART(ActiveScriptSite)
};

#endif  // __MPACTIVESCRIPTSITE_H__
