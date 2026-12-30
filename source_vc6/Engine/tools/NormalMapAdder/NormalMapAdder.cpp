//------------------------------------------------------------------------------
// NormalMapAdder.cpp
//
// Adds the details of one normal map (the noise) to another one (the base)
// (File name and names of the functions reconstructed.)
//------------------------------------------------------------------------------
#include "ltbasedefs.h"
#include "iltstream.h"
#include "FileStream.h"
#include "texturedata.h"
#include "ddsfile.h"
#include <stdio.h>
#include <math.h>

//opens the files that are given on the command line
bool OpenFiles(char** ppArgs, ILTStream*& pBaseFile, ILTStream*& pNoiseFile, ILTStream*& pOutputFile)
{
	pBaseFile = OpenFileStream(ppArgs[1], "rb");
	if(!pBaseFile)
	{
		printf("Error opening base normal map %s\n", ppArgs[1]);
		return false;
	}

	pNoiseFile = OpenFileStream(ppArgs[2], "rb");
	if(!pNoiseFile)
	{
		printf("Error opening noise normal map %s\n", ppArgs[2]);
		return false;
	}

	pOutputFile = OpenFileStream(ppArgs[3], "wb");
	if(!pOutputFile)
	{
		printf("Error opening output normal map %s\n", ppArgs[3]);
		return false;
	}

	return true;
}

const char* GetTextureTypeName(ETextureType eType)
{
	switch(eType)
	{
	case eTexture_2D:
		return "Plain texture";
	case eTexture_CubeMap:
		return "Cube map";
	case eTexture_Volume:
		return "Volume texture";
	}

	return "Invalid";
}

//converts between the value of a color channel and a component of a normal
#define UNPACK_NORMAL(nValue)	(((float)(nValue) * (1.0f / 255.0f) - 0.5f) * 2.0f)

//the scale and the offset are two steps in the original
static inline uint32 PackNormal(float fValue)
{
	fValue = fValue * 0.5f;
	return (uint32)((fValue + 0.5f) * 255.0f);
}

bool AddNormalMaps(CTextureData& Base, CTextureData& Noise, CTextureData& Output)
{
	uint32 nBaseWidth, nBaseHeight, nBaseSlices, nBaseMipMaps;
	Base.GetDimensions(nBaseWidth, nBaseHeight, nBaseSlices, nBaseMipMaps);

	uint32 nNoiseWidth, nNoiseHeight, nNoiseSlices, nNoiseMipMaps;
	Noise.GetDimensions(nNoiseWidth, nNoiseHeight, nNoiseSlices, nNoiseMipMaps);

	if(Base.GetType() != Noise.GetType())
	{
		printf("Error!  Textures are different types:\n    Base : %s\n    Noise : %s\n", GetTextureTypeName(Base.GetType()), GetTextureTypeName(Noise.GetType()));
		return false;
	}

	if((nBaseWidth != nNoiseWidth) || (nBaseHeight != nNoiseHeight) || (nBaseSlices != nNoiseSlices))
	{
		//the last value should be the one of the noise
		printf("Error!  Textures are different sizes:\n    Base : %dx%dx%d\n    Noise : %dx%dx%d\n\n", nBaseWidth, nBaseHeight, nBaseSlices, nNoiseWidth, nNoiseHeight, nBaseSlices);
		return false;
	}

	CTexPixelFormat Format(4, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);

	CTextureData BaseRGB;
	ConvertTexture(Base, Format, BaseRGB);

	CTextureData NoiseRGB;
	ConvertTexture(Noise, Format, NoiseRGB);

	switch(Base.GetType())
	{
	case eTexture_2D:
		Output.Create2D(Format, nBaseWidth, nBaseHeight, 1);
		break;
	case eTexture_CubeMap:
		Output.CreateCubeMap(Format, nBaseWidth, 1);
		break;
	case eTexture_Volume:
		Output.CreateVolume(Format, nBaseWidth, nBaseHeight, nBaseSlices, 1);
		break;
	}

	for(uint32 nSlice = 0; nSlice < nBaseSlices; nSlice++)
	{
		uint32 nOutputWidth, nOutputHeight, nOutputPitch;
		void* pOutput;
		Output.LockSurface(nSlice, 0, nOutputWidth, nOutputHeight, nOutputPitch, pOutput);

		uint32 nBasePitch;
		void* pBase;
		BaseRGB.LockSurface(nSlice, 0, nBaseWidth, nBaseHeight, nBasePitch, pBase);

		uint32 nNoisePitch;
		void* pNoise;
		NoiseRGB.LockSurface(nSlice, 0, nNoiseWidth, nNoiseHeight, nNoisePitch, pNoise);

		for(uint32 nY = 0; nY < nBaseHeight; nY++)
		{
			uint32* pBasePos	= (uint32*)((uint8*)pBase + nY * nBasePitch);
			uint32* pNoisePos	= (uint32*)((uint8*)pNoise + nY * nNoisePitch);
			uint32* pOutputPos	= (uint32*)((uint8*)pOutput + nY * nOutputPitch);

			for(uint32 nX = 0; nX < nBaseWidth; nX++)
			{
				uint32 nBase	= pBasePos[nX];
				uint32 nNoise	= pNoisePos[nX];

				float fBaseX = UNPACK_NORMAL((nBase >> 16) & 0xFF);
				float fBaseY = UNPACK_NORMAL((nBase >> 8) & 0xFF);
				float fBaseZ = UNPACK_NORMAL(nBase & 0xFF);

				float fNoiseX = UNPACK_NORMAL((nNoise >> 16) & 0xFF);
				float fNoiseY = UNPACK_NORMAL((nNoise >> 8) & 0xFF);

				float fX = fBaseX + fNoiseX;
				float fY = fBaseY + fNoiseY;
				float fZ = fBaseZ;

				float fInvMag = 1.0f / (float)sqrt(fX * fX + fY * fY + fZ * fZ);
				fX *= fInvMag;
				fY *= fInvMag;
				fZ *= fInvMag;

				uint32 nRed		= PackNormal(fX);
				uint32 nGreen	= PackNormal(fY);
				uint32 nBlue	= PackNormal(fZ);

				pOutputPos[nX] = (nBase & 0xFF000000) | (nRed << 16) | (nGreen << 8) | nBlue;
			}
		}

		BaseRGB.UnlockSurface(nSlice, 0);
		NoiseRGB.UnlockSurface(nSlice, 0);
		Output.UnlockSurface(nSlice, 0);
	}

	return true;
}

int main(int argc, char* argv[])
{
	if(argc != 4)
	{
		printf("\nInvalid command line parameters.  Run it like this:\n\n    NormalMapAdder BaseNormalMap.dds NoiseNormalMap.dds OutputNormalMap.dds\n\n");
		return -1;
	}

	printf("\nNormal map adder processing:\n   Base normal map: %s\n   Added normal map: %s\n   Output file: %s\n\n", argv[1], argv[2], argv[3]);

	ILTStream* pBaseFile	= NULL;
	ILTStream* pNoiseFile	= NULL;
	ILTStream* pOutputFile	= NULL;

	int nResult = 0;
	if(!OpenFiles(argv, pBaseFile, pNoiseFile, pOutputFile))
		nResult = -1;

	CTextureData Base;
	CTextureData Noise;
	CTextureData Output;

	if(nResult == 0)
	{
		if(!LoadDDS(pBaseFile, Base))
		{
			printf("Error reading base normal map file %s\n", argv[1]);
			nResult = -1;
		}
		else if(!LoadDDS(pNoiseFile, Noise))
		{
			printf("Error reading noise normal map file %s\n", argv[2]);
			nResult = -1;
		}
		else if(!AddNormalMaps(Base, Noise, Output))
		{
			nResult = -1;
		}
		else if(!SaveDDS(Output, pOutputFile))
		{
			printf("Error writing output file %s\n", argv[3]);
			nResult = -1;
		}
	}

	if(pBaseFile)
		pBaseFile->Release();
	if(pNoiseFile)
		pNoiseFile->Release();
	if(pOutputFile)
		pOutputFile->Release();

	if(nResult == 0)
		printf("Finished successfully.\n");

	return nResult;
}
