// stdafx.h
#ifndef __STDAFX_H__
#define __STDAFX_H__

#define VC_EXTRALEAN

#include <afxwin.h>
#include <afxcmn.h>

#include <atlbase.h>
#include <atlcom.h>

#include <vector>

#define DISABLE_MEMORY_TRACKING

#include "ltassert.h"
#include "sys/win/mpstrconv.h"

#include "resource.h"
#include "MPFSNoneEmulation.h"

// The type library of this module, for COMServer.cpp
#define LIBID_MODULE LIBID_MPFSNoneEmulation

#endif  // __STDAFX_H__
