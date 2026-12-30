// ToolsPlatform.h : the platforms that the assets are made for
// (eToolsPlatformCount is the name in the exe, the others follow the type library)

#ifndef __TOOLSPLATFORM_H__
#define __TOOLSPLATFORM_H__

enum EToolsPlatform
{
	eToolsPlatform_Source,
	eToolsPlatform_PC,
	eToolsPlatform_Xenon,
	eToolsPlatformCount
};

inline const char* GetToolsPlatformName(uint32 nPlatform)
{
	switch(nPlatform)
	{
	case eToolsPlatform_Source:	return "Source";
	case eToolsPlatform_PC:		return "PC";
	case eToolsPlatform_Xenon:	return "Xenon";
	default:					return "";
	}
}

//(our name)
inline EToolsPlatform GetToolsPlatform(const char* szPlatform)
{
	if(LTStrIEquals(szPlatform, "Source"))
		return eToolsPlatform_Source;
	if(LTStrIEquals(szPlatform, "PC"))
		return eToolsPlatform_PC;
	if(LTStrIEquals(szPlatform, "Xenon"))
		return eToolsPlatform_Xenon;
	return eToolsPlatformCount;
}

#endif  // __TOOLSPLATFORM_H__
