#ifndef HKPOINTERMAP_H
#define HKPOINTERMAP_H
// Havok (third-party physics library): an open-addressing table of keys
// followed by their values; an empty key slot holds 0.

// hkPointerMap::isValid's answer; a bool member, not hkBool's char: the callers'
// stack layout in retail needs this form
struct hkIndexValid
{
	bool value;

	hkIndexValid(bool value_)
	{
		value = value_;
	}
};

class hkPointerMap
{
public:
	unsigned long *m_elem;
	long m_numElems;
	long m_hashMod;

	~hkPointerMap();
	unsigned long findKey(unsigned long key) const;
	void remove(unsigned long hole);
	int getIterator() const;
	unsigned long getValue(int index) const;
	void setValue(int index, unsigned long value);
	int getNext(int index) const;
	hkIndexValid isValid(int index) const;
	void insert(unsigned long key, unsigned long value);
	void resizeTable(int capacity);
};

#endif
