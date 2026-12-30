// Reference count of the files and folders of the tree. File name, class name and m_nRef come from the assertions of the build of 2007
#ifndef __ARCHIVEREF_H__
#define __ARCHIVEREF_H__

class CArchiveRef
{
public:
	CArchiveRef() : m_nRef(0) {}
	virtual ~CArchiveRef() {}

	virtual int	AddRef()
	{
		return ++m_nRef;
	}

	virtual int	Release()
	{
		if(--m_nRef == 0)
		{
			delete this;
			return 0;
		}
		return m_nRef;
	}

protected:
	int	m_nRef;
};

#endif
