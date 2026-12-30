// Filename inferred from the corresponding WorldPacker code.
#ifndef __PACKEROUTPUT_H__
#define __PACKEROUTPUT_H__

class IPackerOutput;

void SetPackerOutput(IPackerOutput* pOutput);
bool CheckFileWriteable(const char* pszFilename);
void ActivateTask(const char* pszTaskName);
void ReportError(const char* pszMsg, ...);
void ReportMessage(const char* pszMsg, ...);

#endif
