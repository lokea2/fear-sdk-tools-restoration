////////////////////////////////////////////////////////////////
//
// leveltextures.h
//
// The implementation for the dialog that handles reporting the 
// level textures for artist information gathering
//
// Author: John O'Rorke
// Created: 6/17/02
// Modification History:
//
////////////////////////////////////////////////////////////////
#ifndef __LEVELTEXTURESDLG_H__
#define __LEVELTEXTURESDLG_H__

#include "stdafx.h"
#include "resource.h"

#ifndef __FRAMEDIALOG_H__
#	include "mpframedialog.h"
#endif

#ifndef __LEVELTEXTURESOPTIONSDLG_H__
#	include "LevelTexturesOptionsDlg.h"
#endif

class CWorldNode;
class CEditRegion;
class CEditPoly;
class CDEditMaterialInstance;

class CLevelTexturesDlg : 
	public CMPFrameDialog
{
public:

	CLevelTexturesDlg();
	~CLevelTexturesDlg();

	//initializes our icon bitmap. Should be called after new files have been added
	void			UpdateIcons();

private:

	//texture information
	struct STexture
	{
		//texture filename
		CString		m_sFilename;

		//number of times it is used in this level
		uint32		m_nRefCount;

		//other fields from the texture
		uint32		m_nWidth;
		uint32		m_nHeight;
		uint32		m_nMemory;
		uint32		m_nUncompressedMemory;
		uint32		m_nMipMaps;

		CString		m_sFormat;
		CString		m_sTextureType;
	};

	//material information
	struct SMaterial
	{
		//material filename
		CString		m_sFilename;

		//number of times it is used in this level
		uint32		m_nRefCount;

		//the default size
		float		m_fWidth;
		float		m_fHeight;

		//the sizes of all its textures
		uint32		m_nMemory;
		uint32		m_nUncompressedMemory;

		CString		m_sShader;
	};

	enum{	MIN_TEXTURE_SIZE_BITS	= 1,
			MAX_TEXTURE_SIZE_BITS	= 11,
			MIN_TEXTURE_SIZE		= (1<<MIN_TEXTURE_SIZE_BITS),
			MAX_TEXTURE_SIZE		= (1<<MAX_TEXTURE_SIZE_BITS),
			NUM_TEXTURE_SIZES		= 10
		};

	enum {	COMPRESSION_NONE,
			COMPRESSION_DXT1,
			COMPRESSION_DXT3,
			COMPRESSION_DXT5,
			NUM_COMPRESSION_TYPES
		};

	//the columns of the list of textures
	enum {	COL_TEXTURE,
			COL_WIDTH,
			COL_HEIGHT,
			COL_REFCOUNT,
			COL_MEMORY,
			COL_UNCOMPRESSEDMEMORY,
			COL_MIPMAPS,
			COL_FORMAT,
			COL_TEXTURETYPE,

			NUM_TEXTURE_COLS
	};

	//the columns of the list of materials
	enum {	COL_MATERIAL,
			COL_MATERIAL_WIDTH,
			COL_MATERIAL_HEIGHT,
			COL_MATERIAL_REFCOUNT,
			COL_MATERIAL_MEMORY,
			COL_MATERIAL_UNCOMPRESSEDMEMORY,
			COL_MATERIAL_SHADER,

			NUM_MATERIAL_COLS
	};

	//fills out the stats list
	void			AddStat(const char* pszName, uint32 nVal);
	void			FillStatsList();

	//finds a texture that is already in the list
	STexture*		FindTexture(const char* pszFile);

	//This will add a new texture to the list loaded from the specified file
	bool			AddNewTexture(const char* pszFile);

	//This will add a new material, its textures must be in the list
	bool			AddNewMaterial(const char* pszFile, CDEditMaterialInstance* pInstance);

	//this will initialize all the columns
	void			InitColumns();

	//this replaces the columns of the list
	void			InsertColumns(CLevelTexturesColumn* pColumns, uint32 nNumColumns);

	//remembers the widths of the columns
	void			StoreColumnWidths(CLevelTexturesColumn* pColumns, uint32 nNumColumns);
	void			StoreColumnWidths();

	//this will put the data into the table for the appropriate item if it is enabled
	void			AddTableData(uint32 nItem, const CLevelTexturesColumn& Column, const char* pszData);
	void			AddTableData(uint32 nItem, const CLevelTexturesColumn& Column, uint32 nData);
	void			AddTableData(uint32 nItem, const CLevelTexturesColumn& Column, float fData);

	//display either the textures or the materials
	void			ShowTextures();
	void			ShowMaterials();

	//given a texture size it will convert it into an index into the count array
	uint32			TextureSizeToIndex(uint32 nTexSize);

	//the list of textures or materials, and the statistics
	CListCtrl		m_TextureList;
	CListCtrl		m_StatsList;
	CButton			m_SelectBrushes;
	CButton			m_TexturesRadio;
	CButton			m_MaterialsRadio;

	//the reference count of textures of each size
	uint32			m_nTexSizeRefCount[NUM_TEXTURE_SIZES][NUM_TEXTURE_SIZES];

	//reference counts for compression
	uint32			m_nCompressionRefCount[NUM_COMPRESSION_TYPES];

	//the column information
	CLevelTexturesColumn	m_TextureColumns[NUM_TEXTURE_COLS];
	CLevelTexturesColumn	m_MaterialColumns[NUM_MATERIAL_COLS];

	//the number of columns installed on the control
	uint32			m_nNumControlColumns;

	//misc texture counts
	uint32			m_nTotalMemory;
	uint32			m_nTotalUncompressedMemory;

	//what is displayed
	bool			m_bShowTextures;

	CMoArray<STexture>	m_Textures;
	CMoArray<SMaterial>	m_Materials;

	//The bitmap that holds the icon images
	CBitmap			*m_pIconBitmap;

	//Image lists for the items in the list
	CImageList		m_IconList;

	//which brushes are not counted
	bool			m_bIgnoreFrozen;
	bool			m_bIgnoreHidden;

	//determines the number of items selected
	uint32			GetNumSelected();

	//handles updating the various controls
	void			UpdateEnabled();

	void			DoDataExchange(CDataExchange* pDX);

	//arranges the controls
	virtual bool	CreateLayout();
	virtual void	SaveLayout();

	//standard button handlers
	void			OnOK();
	void			OnCancel();

	//handle initialization and loading of icons
	BOOL			OnInitDialog();

	//clears out the old lists and controls
	CListCtrl*		GetTextureList()						{ return &m_TextureList; }
	CListCtrl*		GetStatsList()							{ return &m_StatsList; }
	void			ClearStatsList();
	void			ClearTextureList();
	void			ClearTextureInfo();

	//collects the information of a node and its children
	void			BuildTextureInfoR(const CWorldNode* pNode);

	//adds a texture to the list
	void			AddTexture(const char* pszTextureName);

	//adds the material of a polygon and its textures to the lists
	void			AddMaterial(CEditPoly* pPoly);

	//recursively selects brushes matching the selected texture or material
	void			SelectTextureBrushesR(CEditRegion* pRegion, const CWorldNode* pNode, const CWorldNode* pSelectNode, const char* pszTex);
	void			SelectMaterialBrushesR(CEditRegion* pRegion, const CWorldNode* pNode, const CWorldNode* pSelectNode, const char* pszMaterial);

	//the callbacks for sorting
	static int CALLBACK SortTextureList(LPARAM lParam1, LPARAM lParam2, LPARAM nCol);
	static int CALLBACK SortMaterialList(LPARAM lParam1, LPARAM lParam2, LPARAM nCol);

	//handle the button for saving the list to a csv
	afx_msg void	OnButtonSave();

	//handle the button for editing the options
	afx_msg void	OnButtonOptions();

	//handle the button for updating the texture list
	afx_msg void	OnButtonUpdate();

	//handle the button for selecting the brushes
	afx_msg void	OnButtonSelectBrushes();

	//handle the buttons for the kind of the list
	afx_msg void	OnDisplayChange();

	//handle when the selection changes
	afx_msg void	OnSelectionChange(NMHDR* pmnh, LRESULT* pResult);

	//handle a column click on the texture list
	afx_msg void	OnSortItems(NMHDR * pNotifyStruct, LRESULT * pResult);

	//handle a double click on a texture
	afx_msg void	OnActivateItem(NMHDR * pNotifyStruct, LRESULT * pResult);


	DECLARE_MESSAGE_MAP()

};

#endif

