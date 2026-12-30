#ifndef RegMgr_H
#define RegMgr_H


// Includes...

#include "lith.h"
#include "winreg.h"


// Classes...

class CRegMgr {
public:

  CRegMgr() { m_bInitialized = FALSE; };
  ~CRegMgr() { Term(); };

  // The values are written to the second root key, and read from the first one if they are not in there
  BOOL Init(const char* sCompany, const char* sApp, const char* sVersion, const char* sSubKey = NULL,
			HKEY hReadRootKey = HKEY_LOCAL_MACHINE, HKEY hRootKey = HKEY_CURRENT_USER, const char* sSoftware = "Software");
  void Term();
  BOOL Set(const char* sKey, const char* sValue);
  BOOL Set(const char* sKey, void* pValue, int nLen);
  BOOL Set(const char* sKey, DWORD nValue);
  char* Get(const char* sKey, char* sBuf, UINT32& nBufSize, const char* sDef = NULL);
  DWORD Get(const char* sKey, DWORD nDef = 0);
  void* Get(const char* sKey, void* pBuf, UINT32& nBufSize, void* pDef = NULL, UINT32 nDefSize = 0);
  BOOL Delete(const char* sKey);

private:

  BOOL OpenKey(HKEY hKey, const char* sSubkey, HKEY* phNewKey);
  BOOL CreateKey(HKEY hKey, const char* sSubkey, HKEY* phNewKey);
  BOOL GetValue(HKEY hKey, const char* sKey, void* pBuf, UINT32& nBufSize);

  // The keys that are written
  HKEY m_hRootKey;
  HKEY m_hSoftwareKey;
  HKEY m_hCompanyKey;
  HKEY m_hAppKey;
  HKEY m_hVersionKey;
  HKEY m_hSubKey;

  // The keys that are only read
  HKEY m_hReadRootKey;
  HKEY m_hReadSoftwareKey;
  HKEY m_hReadCompanyKey;
  HKEY m_hReadAppKey;
  HKEY m_hReadVersionKey;
  HKEY m_hReadSubKey;

  BOOL m_bInitialized;
};            

#endif
