// Base of the reference counted objects of the database editor. (The names of the class and of Release are the authors',
// from the asserts; the rest is reconstructed.)
#ifndef __GDBEDITREF_H__
#define __GDBEDITREF_H__

class CGDBEditRef
{
public:
	CGDBEditRef() : m_nRef(0) {}
	virtual ~CGDBEditRef()
	{
#line 61
		LTASSERT(m_nRef == 0, "CGDBEditRef::~CGDBEditRef");
	}

	virtual int AddRef() { return ++m_nRef; }
	virtual int Release()
	{
		--m_nRef;
		if (m_nRef == 0)
		{
			delete this;
			return 0;
		}
#line 72
		LTASSERT(m_nRef > 0, "CGDBEditRef::Release");
		return m_nRef;
	}

protected:
	int m_nRef;
};

#endif
