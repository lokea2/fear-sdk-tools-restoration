#ifndef __STRINGEDITTRANSFER_H__
#define __STRINGEDITTRANSFER_H__

#include <string>
#include <vector>

class CStringEditDoc;

// Names of the transfer interfaces, records and enum values are reconstructed.
enum EStringEditTransfer
{
	eTransferDefault,
	eTransferInteractive,
	eTransferDifference
};

class IStringEditImporter
{
public:
	virtual bool ImportFile(CStringEditDoc* pDoc, const wchar_t* szFile, EStringEditTransfer eMode) = 0;
	virtual void Release() { delete this; }	// there is no virtual destructor: the members of the derived classes are never released (as in the original)
};

class IStringEditExporter
{
public:
	virtual bool ExportFile(CStringEditDoc* pDoc, const wchar_t* szFile, EStringEditTransfer eMode, bool bAll) = 0;
	virtual void Release() { delete this; }	// there is no virtual destructor: the members of the derived classes are never released (as in the original)
};

class CStringEditImportMgr
{
public:
	typedef IStringEditImporter* (*TCreateImporter)();
	static void RegisterImporter(const wchar_t* szExtensions, const wchar_t* szFilter, TCreateImporter pCreate);
	static IStringEditImporter* CreateImporter(const wchar_t* szExtension);
	static void GetFilter(std::wstring& sFilter);
};

class CStringEditExportMgr
{
public:
	typedef IStringEditExporter* (*TCreateExporter)();
	static void RegisterExporter(const wchar_t* szExtensions, const wchar_t* szFilter, TCreateExporter pCreate);
	static IStringEditExporter* CreateExporter(const wchar_t* szExtension);
	static void GetFilter(std::wstring& sFilter);
};

struct SImportColumn
{
	SImportColumn(const wchar_t* wszName) : m_sName(wszName) {}
	std::wstring m_sName;
	int32 m_nColumn;
};

struct SImportFile
{
	SImportFile(const wchar_t* wszFile, const wchar_t* wszName, const wchar_t* wszType, const wchar_t* wszData) :
		m_sFile(wszFile), m_sName(wszName), m_sType(wszType), m_sData(wszData) {}
	std::wstring m_sFile;
	std::wstring m_sName;
	std::wstring m_sType;
	std::wstring m_sData;
};

class CStringEditImportText : public IStringEditImporter
{
public:
	enum EEncoding { eANSI, eUTF16LE, eUTF16BE };

	CStringEditImportText() : m_pCurr(NULL) {}

	virtual bool ImportFile(CStringEditDoc* pDoc, const wchar_t* szFile, EStringEditTransfer eMode);
	bool ReadColumns(wchar_t nDelimiter);
	bool ReadColumns(char nDelimiter);
	const std::vector<SImportColumn>& GetColumns() const { return m_Columns; }

private:
	template<class T> int ReadLine(T*& pLine);
	int SplitLine(wchar_t* pLine, wchar_t nDelimiter);
	int SplitLine(char* pLine, char nDelimiter);
	CStringEditDoc* m_pDoc;
	char* m_pBuffer;
	char* m_pCurr;
	DWORD m_nSize;
	std::vector<SImportColumn> m_Columns;
};

class CStringEditImportCore : public IStringEditImporter
{
public:
	virtual bool ImportFile(CStringEditDoc* pDoc, const wchar_t* szFile, EStringEditTransfer eMode);
	const std::vector<SImportFile>& GetFiles() const { return m_Files; }

private:
	std::vector<SImportFile> m_Files;
};

class CStringEditExportText : public IStringEditExporter
{
public:
	virtual bool ExportFile(CStringEditDoc* pDoc, const wchar_t* szFile, EStringEditTransfer eMode, bool bAll);

private:
	std::vector<bool> m_Columns;
};

class CStringEditExportCore : public IStringEditExporter
{
public:
	virtual bool ExportFile(CStringEditDoc* pDoc, const wchar_t* szFile, EStringEditTransfer eMode, bool bAll);

private:
	std::vector<bool> m_Columns;
};

#endif
