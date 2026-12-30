// The attribute data (schema side) of the value type Sound
#include "stdafx.h"
#include "GDBEditTypeSound.h"
#include "GDBEditTypeFileView.h"
#include "GDBEditTypeFileFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEdit.h"
#include "ltstrutils.h"
#include <mmsystem.h>
static SGDBEditAttribDataRegister s_RegisterSoundData(L"Sound", CGDBEditSchemaAttribDataSound::Create);

CGDBEditSchemaAttribDataSound::CGDBEditSchemaAttribDataSound()
{
}

CGDBEditSchemaAttribDataSound::CGDBEditSchemaAttribDataSound(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribDataFile(Params)
{
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataSound::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataSound* pData = new CGDBEditSchemaAttribDataSound(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataSound::Clone() const
{
	CGDBEditSchemaAttribDataSound* pData = new CGDBEditSchemaAttribDataSound;
	if (!pData)
		return NULL;
	static_cast<CGDBEditSchemaAttribDataFile&>(*pData) = *this;
	pData->AddRef();
	return pData;
}
