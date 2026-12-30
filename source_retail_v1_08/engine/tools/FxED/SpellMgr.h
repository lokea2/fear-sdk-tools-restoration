//------------------------------------------------------------------
//
//   MODULE  : SPELLMGR.H
//
//   PURPOSE : Defines class CSpellMgr
//
//   CREATED : On 10/29/98 At 6:08:04 PM
//
//------------------------------------------------------------------

#ifndef __SPELLMGR__H_
	#define __SPELLMGR__H_

	// Includes....

	#include "linklist.h"
	#include "spell.h"

	class CSpellMgr
	{
		public :

			// Constuctor

											CSpellMgr();

			// Destructor

										   ~CSpellMgr();

			// Member Functions

			void							Term();

			CSpell*							AddSpell();
			void							DeleteSpell(CSpell *pSpell);
			CSpell*							FindSpellByName(const char *sSpellName);

			// The names of the prefab functions are ours

			CEffectPropertySet*				AddPrefab(const CEffectTypeDesc *pTypeDesc);
			void							DeletePrefab(CEffectPropertySet *pPrefab);
			CEffectPropertySet*				FindPrefabByName(const char *sPrefabName);

			void							GetUniqueSpellName(const char *sName, CString &sResult);
			void							GetUniquePrefabName(const char *sName, CString &sResult);

			// Accessors

			CLinkList<CSpell *>*			GetSpells() { return &m_collSpells; }

		protected :

			// Member Variables

			CLinkList<CSpell *>				m_collSpells;
			std::vector<CEffectPropertySet *>	m_collPrefabs;
	};

#endif
