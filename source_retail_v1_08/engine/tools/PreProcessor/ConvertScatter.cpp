// this processes scatter objects and places scatter specific
// information into the blind object data

#include "bdefs.h"
#include "preworld.h"
#include "iltoutconverter.h"
#include "lttransform.h"
#include "ltstrutils.h"
#include "proputils.h"
#include "processing.h"
#include "noise.h"
#include "node_ops.h"
#include "geomroutines.h"
#include "convertscatter.h"


#define SCATTER_BLINDOBJECTID		0x73f53a84		// just a random, but constant 32-bit ID
#define SCATTER_SUBVOLUMEDIMS		512.0f			// maximum length of a side of a scatter subvolume


ILTOutConverter* CreateBlindDataConverter(std::vector<uint8>& buffer);

struct ScatterParticle
{
	LTVector pos;		// particle position (no orientation at this time)
	float scale;		// scale of the particle
	uint8 waveRot;		// 8-bit 0-1 rotation value for orientation of the wave motion
	uint8 waveStart;	// 8-bit 0-1 value for start time of the wave motion
	uint8 offsetIndex;
	uint8 imageIndex;
	CPrePoly* poly;		// source polygon that spawned this particle
};


struct ScatterSubVolume
{
	LTVector pos;
	LTVector dims;
	std::vector<uint32> particles;
};


static inline double drand()
{
	return (double)rand() / (double)RAND_MAX;
}


static inline float Lerp( float t, float x0, float x1 )
{
	return x0 + t * (x1 - x0);
}


static void FillSubVolume( const std::vector<ScatterParticle>& particles, ScatterSubVolume& volume )
{
	volume.particles.clear();
	volume.particles.reserve( 256 );

	if( particles.size() <= 0 )
		return;

	LTVector min = volume.pos - volume.dims;
	LTVector max = volume.pos + volume.dims;

	uint32 curParticle = 0;
	std::vector<ScatterParticle>::const_iterator it;

	bool newBoundsInited = false;
	LTVector newMin, newMax;

	// grab particles that are within the original box
	for( it = particles.begin(); it != particles.end(); it++ )
	{
		LTVector pos = (*it).pos;

		if( (pos.x >= min.x) && (pos.z >= min.z) && (pos.x < max.x) && (pos.z < max.z) )
		{
			if( !newBoundsInited )
			{
				newMin = newMax = pos;
				newBoundsInited = true;
			}

			if( pos.x < newMin.x )
				newMin.x = pos.x;
			else if( pos.x > newMax.x )
				newMax.x = pos.x;
			if( pos.y < newMin.y )
				newMin.y = pos.y;
			else if( pos.y > newMax.y )
				newMax.y = pos.y;
			if( pos.z < newMin.z )
				newMin.z = pos.z;
			else if( pos.z > newMax.z )
				newMax.z = pos.z;

			volume.particles.push_back( curParticle );
		}

		curParticle++;
	}

	// update the dims with the newly calculated dimensions
	LTVector size = newMax - newMin;
	size *= 0.5f;

	volume.pos = newMin + size;
	volume.dims = size;
}


static void CreateSubVolumes( const std::vector<ScatterParticle>& particles, std::vector<ScatterSubVolume>& subVolumes )
{
	std::vector<ScatterParticle>::const_iterator it;

	subVolumes.clear();

	if( particles.size() <= 0 )
		return;

	// get the dims of all the particles
	LTVector min = particles[0].pos;
	LTVector max = min;

	for( it = particles.begin(); it != particles.end(); it++ )
	{
		LTVector curPos = (*it).pos;

		if( curPos.x < min.x )
			min.x = curPos.x;
		else if( curPos.x > max.x )
			max.x = curPos.x;
		if( curPos.y < min.y )
			min.y = curPos.y;
		else if( curPos.y > max.y )
			max.y = curPos.y;
		if( curPos.z < min.z )
			min.z = curPos.z;
		else if( curPos.z > max.z )
			max.z = curPos.z;
	}

	// inflate slightly to get around float precision issues at volume boundaries
	min -= 0.1f;
	max += 0.1f;

	LTVector size = max - min;

	// determine how manu subvolumes it will divide into
	uint32 numXSubVolumes = (uint32)(size.x / SCATTER_SUBVOLUMEDIMS) + 1;
	uint32 numZSubVolumes = (uint32)(size.z / SCATTER_SUBVOLUMEDIMS) + 1;
	uint32 numSubVolumes = numXSubVolumes * numZSubVolumes;

	subVolumes.reserve( numSubVolumes );

	float remainingZSize = size.z;
	float curZMin = min.z;

	for( uint32 z = 0; z < numZSubVolumes; z++ )
	{
		float curZSize = remainingZSize;
		if( curZSize >= SCATTER_SUBVOLUMEDIMS )
		{
			curZSize = SCATTER_SUBVOLUMEDIMS;
			remainingZSize -= SCATTER_SUBVOLUMEDIMS;
		}
		curZSize *= 0.5f;

		float remainingXSize = size.x;
		float curXMin = min.x;

		for( uint32 x = 0; x < numXSubVolumes; x++ )
		{
			float curXSize = remainingXSize;
			if( curXSize >= SCATTER_SUBVOLUMEDIMS )
			{
				curXSize = SCATTER_SUBVOLUMEDIMS;
				remainingXSize -= SCATTER_SUBVOLUMEDIMS;
			}
			curXSize *= 0.5f;

			ScatterSubVolume curVolume;
			curVolume.pos.x = curXMin + curXSize;
			curVolume.pos.z = curZMin + curZSize;
			curVolume.dims.x = curXSize;
			curVolume.dims.z = curZSize;

			// check to see which particles, if any, lie within this volume
			FillSubVolume( particles, curVolume );
			if( curVolume.particles.size() )
				subVolumes.push_back( curVolume );

			curXMin += SCATTER_SUBVOLUMEDIMS;
		}

		curZMin += SCATTER_SUBVOLUMEDIMS;
	}
}


static bool AddScatterBlindData( CPreMainWorld* world, float plantDepth,
	const std::vector<ScatterParticle>& particles, const std::vector<ScatterSubVolume>& subVolumes,
	uint32& blindDataIndex )
{
	if( particles.empty() )
		return false;

	std::vector<uint8> blindData;
	ILTOutConverter* out = CreateBlindDataConverter( blindData );
	if( !out )
		return false;

	*out << uint32(1);
	*out << uint32(subVolumes.size());
	for( std::vector<ScatterSubVolume>::const_iterator volume = subVolumes.begin(); volume != subVolumes.end(); ++volume )
	{
		*out << volume->pos.x;
		*out << (volume->pos.y - plantDepth);
		*out << volume->pos.z;
		*out << volume->dims;
		*out << uint32(volume->particles.size());
		for( std::vector<uint32>::const_iterator it = volume->particles.begin(); it != volume->particles.end(); ++it )
		{
			const ScatterParticle& particle = particles[*it];
			LTVector pos = particle.pos;
			pos.y -= plantDepth;
			*out << pos;
			*out << particle.scale;
			*out << particle.waveRot;
			*out << particle.waveStart;
			*out << particle.offsetIndex;
			*out << particle.imageIndex;
		}
	}

	out->Release();
	return world->AddBlindObjectData( blindData, SCATTER_BLINDOBJECTID, blindDataIndex );
}


static void RemoveOutsideParticles( const LTVector& dims, std::vector<ScatterParticle>& particles )
{
	std::vector<ScatterParticle> inside;
	inside.reserve( particles.size() );
	for( std::vector<ScatterParticle>::iterator it = particles.begin(); it != particles.end(); ++it )
	{
		LTVector pos = it->pos;
		if( -dims.x <= pos.x && -dims.y <= pos.y && -dims.z <= pos.z &&
			pos.x <= dims.x && pos.y <= dims.y && pos.z <= dims.z )
			inside.push_back( *it );
	}
	particles.swap( inside );
}


static bool KillParticle( const LTVector& pos, float alpha, float clumpiness, float clumpSize, float clumpClamp, const LTVector& clumpOffset, float textureClamp )
{
	// kill particles below the alpha clamp cutoff
	if( alpha < textureClamp )
		return true;

	// build up the clumpiness factor
	float noiseValue = (Noise( (pos + clumpOffset) / clumpSize ) + 1.0f) * 0.5f;
	noiseValue = Lerp( (1.0f - clumpiness), noiseValue, 1.0f );

	// kill particles below the clumpiness clamp cutoff
	if( noiseValue < clumpClamp )
		return true;

	// combine the alpha and noise
	float testValue = alpha * noiseValue;

	// do a dice roll to see if this particle should live
	if( drand() <= testValue )
		return false;

	return true;
}


static void ScatterParticlesOnPoly( const LTRigidTransform& inverseTransform, CPrePoly* poly, float density, float clumpiness, float clumpSize,
	float clumpClamp, const LTVector& clumpOffset, float waveSize, float waveDirSize, float scaleRange,
	const char* material, float textureClamp, uint32 numImages, std::vector<ScatterParticle>& particles )
{
	if( material && strlen( material ) )
	{
		const CPreSurface* surface = poly->GetSurface();
		if( surface && surface->m_pMaterialName && LTStrICmp( surface->m_pMaterialName, material ) )
			return;
	}

	int numTris = poly->NumVerts() - 2;
	LTVector v0, v1, v2;
	v0 = poly->Pt( 0 );
	v2 = poly->Pt( 1 );

	for( int i = 0; i < numTris; i++ )
	{
		v1 = v2;
		v2 = poly->Pt( i + 2 );

		// get the area of the triangle
		double area = ((v1 - v0).Cross(v2 - v0)).Mag() * 0.5;

		// determine how many particles to scatter on the triangle
		double fullNumParticles = (density * area) * (1.0 / (256.0 * 256.0));
		int numParticles = (int)fullNumParticles;

		// calculate the probability of the remainder resulting in an additional particle (for smaller triangles)
		if( drand() < (fullNumParticles - numParticles) )
			numParticles++;

		for( ; numParticles > 0; --numParticles )
		{
			float a, b, c;

			// generate random barycentric coordinates within the tri
			b = (float)drand();
			c = (float)drand();

			// clamp the coordinates to within the tri (if in the other half of the parallelogram)
			if( b + c > 1.0f )
			{
				b = 1.0f - b;
				c = 1.0f - c;
			}

			a = 1.0f - b - c;

			// the position of a random point on the triangle
			LTVector particlePos = a*v0 + b*v1 + c*v2;

			// the polygon alpha at this point
			float particleAlpha = a + c + b;

			// check the probability of a particle at this position based on alpha, clumping, etc.
			if( KillParticle( particlePos, particleAlpha, clumpiness, clumpSize, clumpClamp, clumpOffset, textureClamp ) )
				continue;

			ScatterParticle particle;
			particle.pos = inverseTransform * particlePos;
			particle.scale = 1.0f + ((float)drand() * 2.0f - 1.0f) * scaleRange;
			particle.poly = poly;

			// get noise, map it to 0-1, remap 0.3-0.7 to 0-1 (yeah, could be one step, but "math is hard")
			float waveNoise = (Noise(particlePos/waveDirSize) + 1.0f) * 0.5f;
			waveNoise -= 0.3f;
			waveNoise *= 2.5f;
			if( waveNoise < 0.0f )
				waveNoise = 0.0f;
			else if( waveNoise > 1.0f )
				waveNoise = 1.0f;

			// finally map it to 0-255 (255 is less equally represented than 0, but that shouldn't matter)
			particle.waveRot = (uint8)(waveNoise * 255.0f);

			// get noise, map it to 0-1, remap 0.3-0.7 to 0-1 (yeah, could be one step, but "math is hard")
			waveNoise = (Noise(particlePos/waveSize) + 1.0f) * 0.5f;
			waveNoise -= 0.3f;
			waveNoise *= 2.5f;
			if( waveNoise < 0.0f )
				waveNoise = 0.0f;
			else if( waveNoise > 1.0f )
				waveNoise = 1.0f;

			// finally map it to 0-255 (255 is less equally represented than 0, but that shouldn't matter)
			particle.waveStart = (uint8)(waveNoise * 255.0f);

			double randomIndex = drand();
			int offsetIndex = (int)(randomIndex * 255.0);
			if( offsetIndex < 0 )
				particle.offsetIndex = 0;
			else
			{
				particle.offsetIndex = (uint8)offsetIndex;
				if( offsetIndex >= 255 )
					particle.offsetIndex = 255;
			}
			// Retail consumes a second draw and reuses the first sample for the image.
			rand();
			int maxImageIndex = numImages - 1;
			int imageIndex = (int)(numImages * randomIndex);
			if( imageIndex < 0 )
				particle.imageIndex = 0;
			else
			{
				particle.imageIndex = (uint8)imageIndex;
				if( imageIndex >= maxImageIndex )
					particle.imageIndex = (uint8)maxImageIndex;
			}
			particles.push_back( particle );
		}
	}
}


static void GetPoliesInAABB( CPreMainWorld* mainWorld, const LTVector& min, const LTVector& max, std::vector<CPrePoly*>& polies )
{
	if( !mainWorld->m_WorldModels.GetSize() )
		return;

	CPreWorld* world = mainWorld->GetMainWorldBSP();






























































	ASSERT( world );

	for( GPOS pos = world->m_Polies; pos; )
	{
		CPrePoly* curPoly = world->m_Polies.GetNext( pos );

		curPoly->CalcExtents();

		LTVector polyMin = curPoly->m_vExtentsMin;
		LTVector polyMax = curPoly->m_vExtentsMax;

		// check if the AABBs are disjoint (don't really need a full tri to AABB test)
		if( ((min.x > polyMax.x) || (polyMin.x > max.x)) ||
			((min.y > polyMax.y) || (polyMin.y > max.y)) ||
			((min.z > polyMax.z) || (polyMin.z > max.z)) )
				continue;

		// they overlap, so add the polygon to the vector
		polies.push_back( curPoly );
	}
}


bool ConvertScatterVolume( CPreMainWorld* world, CWorldNode* node )
{
	CVectorProp* dimsProp = (CVectorProp*)node->GetPropertyList()->GetMatchingProp( "Dims", LT_PT_VECTOR );
	CRealProp* indexProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "BlindDataIndex", LT_PT_REAL );
	CRealProp* densityProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "Density", LT_PT_REAL );
	CRealProp* plantDepthProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "PlantDepth", LT_PT_REAL );
	CRealProp* clumpinessProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "Clumpiness", LT_PT_REAL );
	CRealProp* clumpSizeProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "ClumpSize", LT_PT_REAL );
	CRealProp* clumpClampProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "ClumpCutoff", LT_PT_REAL );
	CVectorProp* clumpOffsetProp = (CVectorProp*)node->GetPropertyList()->GetMatchingProp( "ClumpOffset", LT_PT_VECTOR );
	CRealProp* waveSizeProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "WaveSize", LT_PT_REAL );
	CRealProp* waveDirSizeProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "WaveDirSize", LT_PT_REAL );
	CRealProp* scaleRangeProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "ScaleRange", LT_PT_REAL );
	CStringProp* textureProp = (CStringProp*)node->GetPropertyList()->GetMatchingProp( "PlacementMaterial", LT_PT_STRING );
	CRealProp* textureClampProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "PlacementCutoff", LT_PT_REAL );
	CRealProp* numImagesProp = (CRealProp*)node->GetPropertyList()->GetMatchingProp( "NumImages", LT_PT_REAL );

	if( !dimsProp || !indexProp || !densityProp || !clumpinessProp || !clumpSizeProp || 
		!waveSizeProp || !scaleRangeProp || !textureProp)
	{
		ReportError( "Found bad ScatterVolume object.  Please update objects before reprocessing." );
		return false;
	}

	const LTRigidTransform transform( node->GetPos(), node->GetRot() );
	const LTRigidTransform inverseTransform = transform.GetInverse();
	indexProp->m_Value = -1.0f;

	LTVector pos = node->GetPos();
	LTVector dims = dimsProp->m_Vector;
	LTVector right, up, forward;
	transform.m_rRot.GetVectors( right, up, forward );

	LTVector bounds;
	bounds.x = (float)fabs( right.x ) * dims.x + (float)fabs( up.x ) * dims.y + (float)fabs( forward.x ) * dims.z;
	bounds.y = (float)fabs( right.y ) * dims.x + (float)fabs( up.y ) * dims.y + (float)fabs( forward.y ) * dims.z;
	bounds.z = (float)fabs( right.z ) * dims.x + (float)fabs( up.z ) * dims.y + (float)fabs( forward.z ) * dims.z;

	std::vector<CPrePoly*> polies;
	GetPoliesInAABB( world, pos - bounds, pos + bounds, polies );

	// no touching polies were found, do nothing
	if( polies.empty() )
		return true;

	// get the desired particle density
	float density = densityProp->m_Value;
	if( density <= 0.0f )
		return true;

	// get the desired plant depth
	float plantDepth = (plantDepthProp ? plantDepthProp->m_Value : 0.0f);

	// get the desired clumpiness
	float clumpiness = clumpinessProp->m_Value;
	float clumpSize = clumpSizeProp->m_Value;

	// get the clump clamp value
	float clumpClampValue = (clumpClampProp ? clumpClampProp->m_Value : 0.0f);

	// get the clump offset
	LTVector clumpOffset = (clumpOffsetProp ? clumpOffsetProp->m_Vector : LTVector(0.0f,0.0f,0.0f));

	// get the placement clamp value
	float textureClampValue = (textureClampProp ? textureClampProp->m_Value : 0.0f );

	// get the desired wave size
	float waveSize = waveSizeProp->m_Value;

	// get the desired wave direction size
	float waveDirSize = (waveDirSizeProp ? waveDirSizeProp->m_Value : waveSize );

	// get the desired scale range (1.0 +/- scalerange)
	float scaleRange = scaleRangeProp->m_Value;

	// Determine how many images the ScatterVolume can select.
	uint32 numImages;
	if( numImagesProp )
	{
		int rounded = (int)(numImagesProp->m_Value + 0.5f);
		if( rounded >= 1 )
			numImages = rounded < 255 ? rounded : 255;
		else
			numImages = 1;
	}
	else
		numImages = 1;
	// Read the material filter used by the polygon sampler.
	const char* texture = textureProp->GetString();
	if( !texture )
		return true;

	std::vector<ScatterParticle> particles;
	particles.reserve( 4096 );

	// loop over the polygons, scattering particles on each
	std::vector<CPrePoly*>::iterator it = polies.begin();
	for( ; it != polies.end(); it++ )
	{
		ScatterParticlesOnPoly( inverseTransform, *it, density, clumpiness, clumpSize, clumpClampValue, clumpOffset, waveSize, waveDirSize, scaleRange, texture, textureClampValue, numImages, particles );
	}

	// remove any particles outside the AABB
	RemoveOutsideParticles( dims, particles );

	// sort the particles into subvolumes
	std::vector<ScatterSubVolume> subVolumes;
	CreateSubVolumes( particles, subVolumes );

	uint32 blindDataIndex;
	if( !AddScatterBlindData( world, plantDepth, particles, subVolumes, blindDataIndex ) )
		return false;

	indexProp->m_Value = (float)blindDataIndex + 0.1f;
	return true;
}


static uint32 FindObjectsOfType( CPreMainWorld* world, const char* objectType, std::vector<CWorldNode*>& objects )
{
	objects.clear();

	for( uint32 curObj = 0; curObj < world->m_Objects; curObj++ )
	{
		CBaseEditObj* pObj = world->m_Objects[curObj];

		if( pObj->GetType() != Node_Object )
			continue;

		if( const char* className = pObj->GetClassName() )
		{
			if( strcmp( className, objectType ) == 0 )
				objects.push_back( pObj );
		}
	}

	return objects.size();
}


// given a world, this will go through finding ScatterVolume
// objects and store preprocessed information about them into
// the worlds blind object data
bool ConvertScatter( CPreMainWorld* world )
{
	std::vector<CWorldNode*> scatterVolumes;

	// force noise to initialize so it doesn't trample our srand :)
	Noise( LTVector(0.0f,0.0f,0.0f) );

	srand( 1337 );

	FindObjectsOfType( world, "ScatterVolume", scatterVolumes );

	std::vector<CWorldNode*>::iterator it = scatterVolumes.begin();

	for( ; it != scatterVolumes.end(); it++ )
	{
		if( !ConvertScatterVolume( world, *it ) )
			return false;
	}

	return true;
}
