//-----------------------------------------------------------------------------------------
// WaveConv.cpp
//
// WaveConv: decompresses a wave file of the game. (The name of the file is ours, by its
// place in the exe: after wave_compression.cpp.)
//
//-----------------------------------------------------------------------------------------
#include "wave_compression.h"
#include <stdio.h>

int main(int argc, char* argv[])
{
	if(argc <= 2)
	{
		printf("Monolith Wave Converter\n");
		printf("A tool used to decompress our compressed wave files\n\n");
		printf("Usage: WaveConv <InFile> <OutFile> [-decompress]\n\n");
		printf("   <InFile>\t\t- The input file to be modified\n");
		printf("   <OutFile>\t\t- The output file that will contain the change\n");
		printf("   -decompress\t\t- Decompress the InFile (this is the default)\n");
		printf("\n");
		return 1;
	}

	CWaveCompression Wave;

	if(!Wave.LoadFile(argv[1]))
		return -2;

	BYTE* pData = NULL;
	DWORD dwSize;
	if(!Wave.Decompress(&pData, &dwSize))
		return -3;

	Wave.SaveFile(argv[2], pData, dwSize);

	if(pData)
		delete [] pData;

	return 0;
}
