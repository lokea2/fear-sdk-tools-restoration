// oldio.h
//
// The "classic" iostream classes of Visual C++ 6 (<iostream.h>, <fstream.h>).
// Microsoft's own headers are not on the Service Pack 5 disc. These declarations
// are ours: written from the published class reference and from the layout and the
// calls that are visible in the exes. Only what the tools use is declared.
#ifndef __OLDIO_H__
#define __OLDIO_H__

#ifdef OLDIO_DLL		// test builds only: take the classes from msvcirt.dll
#define OLDIO_API __declspec(dllimport)
#else
#define OLDIO_API
#endif

typedef long streampos;
typedef long streamoff;

class streambuf;
class ostream;

class OLDIO_API ios
{
public:
	enum io_state  { goodbit = 0, eofbit = 1, failbit = 2, badbit = 4 };
	enum open_mode { in = 1, out = 2, ate = 4, app = 8, trunc = 0x10, nocreate = 0x20, noreplace = 0x40, binary = 0x80 };
	enum seek_dir  { beg = 0, cur = 1, end = 2 };

	ios(streambuf*);
	virtual ~ios();

	int good() const { return state == 0; }
	int bad() const { return state & badbit; }
	int eof() const { return state & eofbit; }
	int fail() const { return state & (badbit | failbit); }
	int rdstate() const { return state; }

protected:
	ios();
	ios(const ios&);
	ios& operator=(const ios&);

	streambuf*	bp;
	int			state;
	int			ispecial;
	int			ospecial;
	int			isfx_special;
	int			osfx_special;
	int			x_delbuf;
	ostream*	x_tie;
	long		x_flags;
	int			x_precision;
	char		x_fill;
	int			x_width;
#ifdef OLDIO_DLL		// the multithreaded library has its lock here
	int			x_dolock;
	int			x_lock[6];
#endif
};

class OLDIO_API ostream : virtual public ios
{
public:
	ostream(streambuf*);
	virtual ~ostream();

	ostream& flush();

	ostream& operator<<(ostream& (__cdecl* _f)(ostream&)) { (*_f)(*this); return *this; }
	ostream& operator<<(ios& (__cdecl* _f)(ios&));
	ostream& operator<<(const char*);
	ostream& operator<<(char);
	ostream& operator<<(int);
	ostream& operator<<(unsigned int);
	ostream& operator<<(long);
	ostream& operator<<(unsigned long);
	ostream& operator<<(float);
	ostream& operator<<(double);
	ostream& operator<<(const void*);

	ostream& put(char);
	ostream& write(const char*, int);

protected:
	ostream();
	int		x_floatused;
};

class OLDIO_API istream : virtual public ios
{
public:
	istream(streambuf*);
	virtual ~istream();

	istream& operator>>(char*);
	istream& operator>>(char&);
	istream& operator>>(short&);
	istream& operator>>(int&);
	istream& operator>>(unsigned int&);
	istream& operator>>(long&);
	istream& operator>>(unsigned long&);
	istream& operator>>(float&);
	istream& operator>>(double&);

	istream& read(char*, int);
	istream& getline(char*, int, char = '\n');

protected:
	istream();
	int		x_gcount;
	int		_fGline;
};

inline ostream& __cdecl flush(ostream& _outs) { return _outs.flush(); }
inline ostream& __cdecl endl(ostream& _outs) { return _outs << '\n' << flush; }

class OLDIO_API ostream_withassign : public ostream
{
public:
	ostream_withassign();
	~ostream_withassign();
};

extern OLDIO_API ostream_withassign cout;
extern OLDIO_API ostream_withassign cerr;

class OLDIO_API filebuf
{
public:
	static const int openprot;
	static const int sh_none;
	static const int sh_read;
	static const int sh_write;
};

class OLDIO_API ifstream : public istream
{
public:
	ifstream();
	ifstream(const char*, int = ios::in, int = filebuf::openprot);
	~ifstream();
	void close();
};

class OLDIO_API ofstream : public ostream
{
public:
	ofstream();
	ofstream(const char*, int = ios::out, int = filebuf::openprot);
	~ofstream();
	void close();
};

#endif
