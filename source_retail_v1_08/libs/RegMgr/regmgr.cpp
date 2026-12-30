// Copyright 1998-1999, Monolith Productions, Inc.

#include "windows.h"
#include "ltbasedefs.h"
#include "ltstrutils.h"
#include "regmgr.h"

void CRegMgr::Term() {
  if (m_bInitialized) {
    RegCloseKey(m_hReadSoftwareKey);
    RegCloseKey(m_hReadCompanyKey);
    RegCloseKey(m_hReadAppKey);
    RegCloseKey(m_hReadVersionKey);
    RegCloseKey(m_hReadSubKey);

    RegCloseKey(m_hSoftwareKey);
    RegCloseKey(m_hCompanyKey);
    RegCloseKey(m_hAppKey);
    RegCloseKey(m_hVersionKey);
    RegCloseKey(m_hSubKey);
  }
  m_bInitialized = FALSE;
}

BOOL CRegMgr::Set(const char* sKey, const char* sValue) {
  if (m_bInitialized && sKey && sValue &&
      RegSetValueEx(m_hSubKey,sKey,0,REG_SZ,(const unsigned char*)sValue,strlen(sValue)+1) == ERROR_SUCCESS)
    return TRUE;

  return FALSE;
}

BOOL CRegMgr::Set(const char* sKey, void* pValue, int nLen) {
  if (m_bInitialized && sKey && pValue &&
      RegSetValueEx(m_hSubKey,sKey,0,REG_BINARY,(const unsigned char*)pValue,nLen) == ERROR_SUCCESS)
    return TRUE;

  return FALSE;
}

BOOL CRegMgr::Set(const char* sKey, DWORD nValue) {
  if (m_bInitialized && sKey &&
      RegSetValueEx(m_hSubKey,sKey,0,REG_DWORD,(const unsigned char*)&nValue,sizeof(nValue)) == ERROR_SUCCESS)
    return TRUE;

  return FALSE;
}

BOOL CRegMgr::Delete(const char* sKey) {
  if (m_bInitialized && sKey &&
      RegDeleteValue(m_hSubKey,sKey) == ERROR_SUCCESS)
    return TRUE;

  return FALSE;
}

BOOL CRegMgr::OpenKey(HKEY hKey, const char* sSubKey, HKEY* phNewKey) {
  return RegOpenKeyEx(hKey, sSubKey, 0, KEY_READ, phNewKey) == ERROR_SUCCESS;
}

BOOL CRegMgr::CreateKey(HKEY hKey, const char* sSubKey, HKEY* phNewKey) {
  if (sSubKey && !LTStrEquals("", sSubKey))
    return RegCreateKeyEx(hKey, sSubKey, 0, "", REG_OPTION_NON_VOLATILE, KEY_READ | KEY_WRITE, NULL, phNewKey, NULL) == ERROR_SUCCESS;
  else
    return RegOpenKeyEx(hKey, sSubKey, 0, KEY_READ | KEY_WRITE, phNewKey) == ERROR_SUCCESS;
}

BOOL CRegMgr::GetValue(HKEY hKey, const char* sKey, void* pBuf, UINT32& nBufSize) {
  DWORD nSize = nBufSize;
  if (RegQueryValueEx(m_hSubKey,sKey,0,NULL,(unsigned char*)pBuf,&nSize) == ERROR_SUCCESS) {
    nBufSize = nSize;
    return TRUE;
  }
  return FALSE;
}

BOOL CRegMgr::Init(const char* sCompany, const char* sApp, const char* sVersion, const char* sSubKey,
				   HKEY hReadRootKey, HKEY hRootKey, const char* sSoftware)
{
  if (!m_bInitialized) {
    m_hReadRootKey = hReadRootKey;
    m_hRootKey = hRootKey;

    if (CreateKey(m_hRootKey, sSoftware, &m_hSoftwareKey) &&
        CreateKey(m_hSoftwareKey, sCompany, &m_hCompanyKey) &&
        CreateKey(m_hCompanyKey, sApp, &m_hAppKey) &&
        CreateKey(m_hAppKey, sVersion, &m_hVersionKey) &&
        CreateKey(m_hVersionKey, sSubKey, &m_hSubKey)) {
      m_bInitialized = TRUE;
    }

    // These do not have to exist
    if (OpenKey(m_hReadRootKey, sSoftware, &m_hReadSoftwareKey) &&
        OpenKey(m_hReadSoftwareKey, sCompany, &m_hReadCompanyKey) &&
        OpenKey(m_hReadCompanyKey, sApp, &m_hReadAppKey) &&
        OpenKey(m_hReadAppKey, sVersion, &m_hReadVersionKey)) {
      OpenKey(m_hReadVersionKey, sSubKey, &m_hReadSubKey);
    }
  }

  return m_bInitialized;
}

void* CRegMgr::Get(const char* sKey, void* pBuf, UINT32& nBufSize, void* pDef, UINT32 nDefSize) {
  if (m_bInitialized && sKey && pBuf) {
    if (GetValue(m_hSubKey, sKey, pBuf, nBufSize) || GetValue(m_hReadSubKey, sKey, pBuf, nBufSize))
      return pBuf;

    if (pDef && (nBufSize >= nDefSize)) {
      memcpy(pBuf,pDef,nDefSize);
      nBufSize = nDefSize;
      return pBuf;
    }
  }

  return NULL;
}

char* CRegMgr::Get(const char* sKey, char* sBuf, UINT32& nBufSize, const char* sDef) {
  return (char*)Get(sKey, (void*)sBuf, nBufSize, (void*)sDef, LTStrLen(sDef));
}

DWORD CRegMgr::Get(const char* sKey, DWORD nDef) {
  if (m_bInitialized && sKey) {
    void* pValue = NULL;
    UINT32 nBufSize = sizeof(DWORD);

    if (GetValue(m_hSubKey, sKey, pValue, nBufSize) || GetValue(m_hReadSubKey, sKey, pValue, nBufSize))
      return (DWORD)pValue;
  }

  return nDef;
}
