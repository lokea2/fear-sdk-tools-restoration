# Microsoft Developer Studio Project File - Name="NormalMapAdder" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Console Application" 0x0103

CFG=NormalMapAdder - Win32 Release
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "NormalMapAdder - Win32 Release" (based on "Win32 (x86) Console Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
CPP=cl.exe
RSC=rc.exe
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\..\..\built\Release"
# PROP Intermediate_Dir "..\..\..\built\obj\NormalMapAdder"
# PROP Target_Dir ""
# ADD CPP /nologo /ML /W3 /GX /O2 /I "." /I "..\..\sdk\inc_2002" /I "..\..\libs\texturemgr" /I "..\shared\engine" /I "..\..\..\libs\stdlith" /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /D "LTMEMTRACK" /FD /c
BSC32=bscmake.exe
LINK32=link.exe
# ADD LINK32 s3tc.lib libc.lib kernel32.lib /nologo /subsystem:console /machine:I386
# Begin Target

# Name "NormalMapAdder - Win32 Release"
# Begin Source File

SOURCE=..\shared\engine\genltstream.cpp
# End Source File
# Begin Source File

SOURCE=.\NormalMapAdder.cpp
# End Source File
# Begin Source File

SOURCE=.\FileStream.cpp
# End Source File
# Begin Source File

SOURCE=..\..\libs\texturemgr\ltmemtrack.cpp
# End Source File
# Begin Source File

SOURCE=..\..\libs\texturemgr\texturedata.cpp
# End Source File
# Begin Source File

SOURCE=..\..\libs\texturemgr\converttexture.cpp
# End Source File
# Begin Source File

SOURCE=..\..\libs\texturemgr\texpixelformat.cpp
# End Source File
# Begin Source File

SOURCE=..\..\libs\texturemgr\ddsload.cpp
# End Source File
# Begin Source File

SOURCE=..\..\libs\texturemgr\ddssave.cpp
# End Source File
# Begin Source File

SOURCE=..\..\libs\texturemgr\convertpixels.cpp
# End Source File
# Begin Source File

SOURCE=..\..\libs\texturemgr\convertdxt.cpp
# End Source File
# Begin Source File

SOURCE=..\..\libs\texturemgr\convertrgb.cpp
# End Source File
# End Target
# End Project
