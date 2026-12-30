# Microsoft Developer Studio Project File - Name="lipcompiler" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Console Application" 0x0103

CFG=lipcompiler - Win32 Release
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "lipcompiler - Win32 Release" (based on "Win32 (x86) Console Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
CPP=cl.exe
RSC=rc.exe
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\..\..\built\Release"
# PROP Intermediate_Dir "..\..\..\built\obj\lipcompiler"
# PROP Target_Dir ""
# ADD CPP /nologo /ML /W3 /GX /O2 /I "..\..\sdk\inc" /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /FD /c
BSC32=bscmake.exe
LINK32=link.exe
# ADD LINK32 kernel32.lib /nologo /subsystem:console /machine:I386
# Begin Target

# Name "lipcompiler - Win32 Release"
# Begin Source File

SOURCE=.\commandlineparser.cpp
# End Source File
# Begin Source File

SOURCE=.\main.cpp
# End Source File
# End Target
# End Project
