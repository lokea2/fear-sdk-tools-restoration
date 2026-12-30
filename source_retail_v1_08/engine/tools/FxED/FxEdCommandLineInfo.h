//------------------------------------------------------------------
//
//   MODULE  : FXEDCOMMANDLINEINFO.H
//
//   PURPOSE : Command line of the editor
//
//   The names of this file, of the class and of its members are ours.
//
//------------------------------------------------------------------

#ifndef __FXEDCOMMANDLINEINFO_H__
#define __FXEDCOMMANDLINEINFO_H__

class CFxEdCommandLineInfo : public CCommandLineInfo
{
	public :

		CFxEdCommandLineInfo() : m_bUpdateFx(FALSE) {}

		virtual void				ParseParam(const char *pszParam, BOOL bFlag, BOOL bLast);

		// -UpdateFx DIRECTORY : loads and saves all effect files below the directory

		BOOL						m_bUpdateFx;
		CString						m_sUpdateDir;

	private :

		void						ParseParamFlag(const char *pszParam);
		void						ParseParamNotFlag(const char *pszParam);
		void						MakeLongPath(CString &sPath);
};

#endif
