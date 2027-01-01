#include "gosAsset2Builder_glb_importer.h"
#include "../../gosShape/gosShapeImport_arrays.h"
#include "../../gos/gos.h"
#include "../../gos/gosUtils.h"


#undef	GOS__glTF_VERBOSE
#define GOS__glTF_SAVE_IMPORTED_INI_FILE


using namespace gos;
using namespace gos::asset2;
using namespace gos::shape;



/************************************************************************************************************************************
 * 
 * Result
 * 
 * 
 *************************************************************************************************************************************/
void Importer_glb::Result::reset()
{
	allocator=NULL; 
	numShapes=0; shapeList=NULL; 
	skeleton.reset(); shapeNameList=NULL; bSkeletonIsResolved=false; 
	num_mesh=0; mesh_list=NULL; 
	num_material=0; materialNameList=NULL; material_list=NULL; 
	num_images = 0; image_list = NULL;
	num_textures = 0; texture_list = NULL;
}

void Importer_glb::Result::free()
{ 
	if (NULL == allocator) return;
	if (shapeList)
	{
		for (u32 i = 0; i < numShapes; i++)
		{
			shape::shapeFree(allocator, &shapeList[i]);
			GOSFREE(allocator, shapeNameList[i]);
		}
		for (u32 i = 0; i < num_material; i++)
		{
			GOSFREE(allocator, materialNameList[i]);
		}
		for (u32 i = 0; i < num_mesh; i++)
		{
			GOSFREE(allocator, mesh_list[i].mesh_name);
		}

		GOSFREE(allocator, shapeList);
		GOSFREE(allocator, shapeNameList);
		GOSFREE(allocator, materialNameList);
		GOSFREE(allocator, material_list);
		GOSFREE(allocator, mesh_list);
		numShapes = num_mesh = num_material = 0;
	}
	gos::skeleton::free(skeleton);

	if (NULL != image_list)
	{
		for (u32 i=0; i<num_images; i++)
		{
			GOSFREE(allocator, image_list[i].uri);
		}
		GOSFREE(allocator, image_list);
	}

	if (NULL != texture_list)
	{
		GOSFREE(allocator, texture_list);
	}


	reset();
}

const gos::Bone* Importer_glb::Result::priv_skeleton_clone_and_resolve (gos::Skeleton *out) const
{
	assert (NULL != out);
	skeleton::clone (skeleton, gos::get_scrap_allocator(), out);

	mat4x4f matW;
	matW.identity();
	skeleton::resolve (skeleton, matW, out);
	return skeleton::get_bone_list(*out);
}

void Importer_glb::Result::calc_AABB (geom::AABB3 *out) const
{
	assert (NULL != out);

	gos::Skeleton sk;
	const gos::Bone *boneList = priv_skeleton_clone_and_resolve (&sk);

	for (u32 i=0; i<num_mesh; i++)
	{
		const u32 shape_index = mesh_list[i].shape_index;
		const u32 bone_index = mesh_list[i].bone_index;

		vec3f vmin, vmax;
		shape::shapeCalcAABB (&shapeList[shape_index], &vmin, &vmax);

		geom::AABB3 aabb2;
		aabb2.setByMinMax (vmin, vmax);
		aabb2.matrixTransform (boneList[bone_index].matrix);

		if (0 == i)
			(*out) = aabb2;
		else
			(*out) += aabb2;
	}

	skeleton::free (sk);
}

void Importer_glb::Result::scale (const vec3f &s)
{
	if (priv_is_skeleton_resolved())
	{
		for (u32 i=0; i<numShapes; i++)
		{
			shape::shapeScale (&shapeList[i], s);
		}
	}
	else
	{
		skeleton::scale (skeleton, s);
	}
}

void Importer_glb::Result::translate (const vec3f &tr)
{
	if (priv_is_skeleton_resolved())
	{
		for (u32 i=0; i<numShapes; i++)
		{
			shape::shapeTranslate (&shapeList[i], tr);
		}
	}
	else
	{
		skeleton::translate (skeleton, tr);
	}
}

void Importer_glb::Result::skeleton_resolve()
{
	if (priv_is_skeleton_resolved())
		return;

	//posso risolvere lo sk solo se non esistono mesh che referenziano
	//la stessa shape (se 2 o + mesh referenziano la stessa shape, vuol dire
	//che devo mantenere le matrici delle bone per trasformare la shape)
	for (u32 i=0; i<num_mesh; i++)
	{
		if (mesh_list[i].shape_instance_index > 0)
			return;
	}

	bSkeletonIsResolved = true;

	//risolvo le shape 
	gos::Skeleton sk;
	const gos::Bone *boneList = priv_skeleton_clone_and_resolve (&sk);

	for (u32 i=0; i<num_mesh; i++)
	{
		const u16 shape_index = mesh_list[i].shape_index;
		const u16 bone_index = mesh_list[i].bone_index;
		
		shape::shapeTransformPos (&shapeList[shape_index], boneList[bone_index].matrix);
		
		mat3x3f matRot;
		boneList[bone_index].matrix.extractRotationMatrix (&matRot);
		shape::shapeRotateNormals (&shapeList[shape_index], matRot);
	}
	skeleton::free (sk);
	
	//tutte le mesh puntano a root
	for (u32 i=0; i<num_mesh; i++)
	{
		mesh_list[i].bone_index = 0;
		mesh_list[i].shape_instance_index = 0;
	}


	//elimino il vecchio sk e ne creo uno nuovo con solo root
	gos::Allocator *allocator = skeleton.allocator;
	skeleton::free (skeleton);

	skeleton::Builder skb;
	skb.begin ("root", NULL);
	skb.end (allocator, &skeleton);
}


/************************************************************************************************************************************
 * 
 * AvailVtxChannel
 * 
 * 
 *************************************************************************************************************************************/
void Importer_glb::AvailVtxChannel::addAccessorIndex (u32 accessorIndex, eVtxLayoutSemantic semantic, u32 index, eDataFormat fmt)
{
	if (numElem >= MAX_NUM_ELEM)
		return;
	elem[numElem++] = VtxElem::define (accessorIndex, semantic, index, fmt);
}

bool Importer_glb::AvailVtxChannel::getAccessorIndex (eVtxLayoutSemantic semantic, u32 index, eDataFormat fmt, u32 *out_accessorIndex) const
{
	const u32 key = VtxElem::buildSearchKey (semantic, index, fmt);
	for (u32 i=0; i<numElem; i++)
	{
		if (VtxElem::doesKeyMatch (elem[i], key, out_accessorIndex))
			return true;
	}
	return false;
}



/************************************************************************************************************************************
 * 
 * sAccessors
 * 
 * 
 *************************************************************************************************************************************/
Importer_glb::sAccessors::eFmt Importer_glb::sAccessors::parseComponentType (u32 num)
{
	switch (num)
	{
	default:
		DBGBREAK;
		return eFmt::unknown;
	case 5120: return eFmt::_i8;
	case 5121: return eFmt::_u8;
	case 5122: return eFmt::_i16;
	case 5123: return eFmt::_u16;
	case 5124: return eFmt::_i32;
	case 5125: return eFmt::_u32;
	case 5126: return eFmt::_f32;
	}
}

Importer_glb::sAccessors::eType Importer_glb::sAccessors::parseType (const char *name)
{
	if (strcmp (name, "SCALAR") == 0)	return eType::scalar;
	if (strcmp (name, "VEC2") == 0)	return eType::vec2;
	if (strcmp (name, "VEC3") == 0)	return eType::vec3;
	if (strcmp (name, "VEC4") == 0)	return eType::vec4;
	if (strcmp (name, "MAT2") == 0)	return eType::matrix2;
	if (strcmp (name, "MAT3") == 0)	return eType::matrix3;
	if (strcmp (name, "MAT4") == 0)	return eType::matrix4;
	DBGBREAK;
	return eType::unknown;
	
}

eDataFormat Importer_glb::sAccessors::toVtxLayoutFmt() const
{
	switch (fmt)
	{
	default:
		break;

	case eFmt::_i8:
		switch (type)
		{
			default: break;
			case eType::scalar:	return eDataFormat::_1i8;
			case eType::vec2:	return eDataFormat::_2i8;
			case eType::vec3:	return eDataFormat::_3i8;
			case eType::vec4:	return eDataFormat::_4i8;
		}
		break;

	case eFmt::_u8:
		switch (type)
		{
			default: break;
			case eType::scalar:	return eDataFormat::_1u8;
			case eType::vec2:	return eDataFormat::_2u8;
			case eType::vec3:	return eDataFormat::_3u8;
			case eType::vec4:	return eDataFormat::_4u8;
		}
		break;

	case eFmt::_i16:
		switch (type)
		{
			default: break;
			case eType::scalar:	return eDataFormat::_1i16;
			case eType::vec2:	return eDataFormat::_2i16;
			case eType::vec3:	return eDataFormat::_3i16;
			case eType::vec4:	return eDataFormat::_4i16;
		}
		break;

	case eFmt::_u16:
		switch (type)
		{
			default: break;
			case eType::scalar:	return eDataFormat::_1u16;
			case eType::vec2:	return eDataFormat::_2u16;
			case eType::vec3:	return eDataFormat::_3u16;
			case eType::vec4:	return eDataFormat::_4u16;
		}
		break;

	case eFmt::_i32:
		switch (type)
		{
			default: break;
			case eType::scalar:	return eDataFormat::_1i32;
			case eType::vec2:	return eDataFormat::_2i32;
			case eType::vec3:	return eDataFormat::_3i32;
			case eType::vec4:	return eDataFormat::_4i32;
		}
		break;

	case eFmt::_u32:
		switch (type)
		{
			default: break;
			case eType::scalar:	return eDataFormat::_1u32;
			case eType::vec2:	return eDataFormat::_2u32;
			case eType::vec3:	return eDataFormat::_3u32;
			case eType::vec4:	return eDataFormat::_4u32;
		}
		break;

	case eFmt::_f32:
		switch (type)
		{
			default: break;
			case eType::scalar:	return eDataFormat::_1f32;
			case eType::vec2:	return eDataFormat::_2f32;
			case eType::vec3:	return eDataFormat::_3f32;
			case eType::vec4:	return eDataFormat::_4f32;
		}
		break;		
	}

	DBGBREAK;
	return eDataFormat::_unknown;
}

/************************************************************************************************************************************
 * 
 * Importer_glb
 * 
 * 
 *************************************************************************************************************************************/
Importer_glb::Importer_glb()
{
	localAllocator = gos::get_scrap_allocator();
	json = NULL;
	bin = NULL;
	rootBone.reset();

	bufferViewList.setup (localAllocator, 128);
	accessorsList.setup (localAllocator, 128);
	nodesList.setup (localAllocator, 128);
	shapesInMesh.setup (localAllocator, 1024);
	meshesList.setup (localAllocator, 1024);
	shapeList.setup (localAllocator, 1024);
	shapeNameList.setup (localAllocator, 1024);
	materialNameList.setup (localAllocator, 256);
	materialList.setup (localAllocator, 1024);
	imageList.setup (localAllocator, 1024);
	uniqueTextureList.setup (localAllocator, 1024);
	proxyTextureList.setup (localAllocator, 1024);
}

//********************************************
Importer_glb::~Importer_glb()
{
	priv_free();

	bufferViewList.unsetup ();
	accessorsList.unsetup ();
	nodesList.unsetup ();
	shapesInMesh.unsetup ();
	meshesList.unsetup ();
	shapeList.unsetup ();
	shapeNameList.unsetup();
	materialNameList.unsetup();
	materialList.unsetup();
	imageList.unsetup();
	uniqueTextureList.unsetup();
	proxyTextureList.unsetup();
}

//********************************************
void Importer_glb::priv_free()
{
	json = NULL;
	bin = NULL;
	bufferViewList.reset();
	accessorsList.reset();
	nodesList.reset();
	shapesInMesh.reset ();
	meshesList.reset ();
	shapeList.reset();
	shapeNameList.reset();
	materialNameList.reset();
	materialList.reset();
	for (u32 i=0; i<imageList.get_num(); i++)
		GOSFREE(localAllocator, imageList(i).uri);
	imageList.reset();
	uniqueTextureList.reset();
	proxyTextureList.reset();
	
	rootBone.deleteAllChildren (localAllocator);
	rootBone.reset();
}

//********************************************
bool Importer_glb::priv_parseBufferView (const gos::IniFileSection *sec, u32 start_of_bin_in_glb_file)
{
	const u32 byteLength = sec->getOrDefaultAsU32("byteLength", u32MAX);
	const u32 byteOffset = sec->getOrDefaultAsU32("byteOffset", u32MAX);

	if (u32MAX == byteOffset || u32MAX == byteLength)
		return false;

	const u32 n = bufferViewList.get_num();
	bufferViewList[n].p = &bin[byteOffset];
	bufferViewList[n].len = byteLength;
	bufferViewList[n].abs_offset_in_glb_file = start_of_bin_in_glb_file + byteOffset;
	return true;
}

//********************************************
bool Importer_glb::priv_parseAccessor (const gos::IniFileSection *sec)
{
	char s[64];
	const u32 bufferView = sec->getOrDefaultAsU32("bufferView", u32MAX);
	const u32 byteOffset = sec->getOrDefaultAsU32("byteOffset", 0);
	const u32 componentType = sec->getOrDefaultAsU32("componentType", u32MAX);
	const u32 count = sec->getOrDefaultAsU32("count", u32MAX);
	sec->getOrDefault ("type", "??", s, sizeof(s));

	if (u32MAX == bufferView || u32MAX == count)
		return false;
	if (bufferView >= bufferViewList.get_num())
		return false;

	const u32 n = accessorsList.get_num();
	accessorsList[n].pData = &bufferViewList(bufferView).p[byteOffset];
	accessorsList[n].fmt = sAccessors::parseComponentType(componentType);
	accessorsList[n].count = count;
	accessorsList[n].type = sAccessors::parseType(s);

	if (sAccessors::eFmt::unknown == accessorsList[n].fmt)
		return false;

	if (sAccessors::eType::unknown == accessorsList[n].type)
		return false;

	return true;
}

//********************************************
void Importer_glb::priv_parseMeshAttributes (const gos::IniFileSection *sec, AvailVtxChannel *out) const
{
	u32 accessorIndex;
	out->reset();

	accessorIndex = sec->getOrDefaultAsU32("POSITION", u32MAX);
	if (u32MAX != accessorIndex)
	{
		const eDataFormat accessorFmt =accessorsList(accessorIndex).toVtxLayoutFmt();
		out->addAccessorIndex (accessorIndex, eVtxLayoutSemantic::position, 0, accessorFmt);
	}

	accessorIndex = sec->getOrDefaultAsU32("NORMAL", u32MAX);
	if (u32MAX != accessorIndex)
	{
		const eDataFormat accessorFmt =accessorsList(accessorIndex).toVtxLayoutFmt();
		out->addAccessorIndex (accessorIndex, eVtxLayoutSemantic::normal, 0, accessorFmt);
	}

	accessorIndex = sec->getOrDefaultAsU32("TANGENT", u32MAX);
	if (u32MAX != accessorIndex)
	{
		const eDataFormat accessorFmt =accessorsList(accessorIndex).toVtxLayoutFmt();
		out->addAccessorIndex (accessorIndex, eVtxLayoutSemantic::tangent, 0, accessorFmt);
	}

	accessorIndex = sec->getOrDefaultAsU32("TEXCOORD_0", u32MAX);
	if (u32MAX != accessorIndex)
	{
		const eDataFormat accessorFmt =accessorsList(accessorIndex).toVtxLayoutFmt();
		out->addAccessorIndex (accessorIndex, eVtxLayoutSemantic::texCoord, 0, accessorFmt);
	}

	accessorIndex = sec->getOrDefaultAsU32("TEXCOORD_1", u32MAX);
	if (u32MAX != accessorIndex)
	{
		const eDataFormat accessorFmt =accessorsList(accessorIndex).toVtxLayoutFmt();
		out->addAccessorIndex (accessorIndex, eVtxLayoutSemantic::texCoord, 1, accessorFmt);
	}

	accessorIndex = sec->getOrDefaultAsU32("TEXCOORD_2", u32MAX);
	if (u32MAX != accessorIndex)
	{
		const eDataFormat accessorFmt =accessorsList(accessorIndex).toVtxLayoutFmt();
		out->addAccessorIndex (accessorIndex, eVtxLayoutSemantic::texCoord, 2, accessorFmt);
	}
}

//********************************************
bool Importer_glb::priv_parseMesh (const gos::IniFileSection *sec, const VtxLayout &shape_desired_layout, gos::Allocator *shape_allocator)
{
	const u32 meshNum = meshesList.get_num();
	meshesList[meshNum].begin (shapesInMesh);


	char meshName[256];
	if (!sec->get("name", meshName, sizeof(meshName)))
	{
		sprintf_s (meshName, sizeof(meshName), "noname_%04d", meshNum);
	}
	meshesList[meshNum].set_name(meshName);

	char s[128];
	u32 index = 0;
	while (1)
	{
		sprintf_s (s, sizeof(s), "primitives[%d]", index);
		const gos::IniFileSection *prim = sec->getSubsection(s);
		if (NULL == prim)
			break;
		index++;
	}

	const u32 numPrimitive = index;
	for (index=0; index<numPrimitive; index++)
	{
		sprintf_s (s, sizeof(s), "primitives[%d]", index);
		const gos::IniFileSection *prim = sec->getSubsection(s);
		assert (NULL != prim);

		//informazioni su cosa c'e' di disponibile per ogni vertice (pos, norm, tan....)
		AvailVtxChannel availVtxChannel;
		{
			const gos::IniFileSection *attr = prim->getSubsection("attributes");
			if (NULL == attr)
			{
				gos::logger::err ("Importer_glb::priv_parseMesh(%d) => missing 'attributes' section\n", index);
				return false;
			}
			priv_parseMeshAttributes (attr, &availVtxChannel);
		}

		//recupero index buffer
		const u16 *idxBuffer = NULL;
		u32 numIdx = 0;
		{
			const u32 indices_accessorIndex = prim->getOrDefaultAsU32 ("indices", u32MAX);
			if (u32MAX == indices_accessorIndex)
			{
				gos::logger::err ("Importer_glb::priv_parseMesh(%d) => non 'indexed' mesh are not supported\n", index);
				return false;
			}
			if (accessorsList(indices_accessorIndex).fmt != sAccessors::eFmt::_u16 ||
				accessorsList(indices_accessorIndex).type != sAccessors::eType::scalar)
			{
				gos::logger::err ("Importer_glb::priv_parseMesh(%d) => index buffer is not in u16 format\n", index);
				return false;
			}

			idxBuffer = reinterpret_cast<const u16*> (accessorsList(indices_accessorIndex).pData);
			numIdx = accessorsList(indices_accessorIndex).count;
		}


		//tipo di primitiva (supporto solo triangle)
		const u32 primitiveType = prim->getOrDefaultAsU32 ("mode", 4);
		if (4 != primitiveType)
		{
			gos::logger::err ("Importer_glb::priv_parseMesh(%d) => non 'primitive type' other than 'tris' are not supported\n", index);
			return false;
		}		

		//preparo l'importer e creo la shape
		shape::VtxLayoutReader vtxLayoutR (&shape_desired_layout);

#define IMPORTA_USANDO_FACELIST

#ifdef IMPORTA_USANDO_IDXBUFFER
		shape::ArraysImporter imp;
		imp.beginUsingRealIdxBuffer (shapeOut.vtxLayot, idxBuffer, numIdx);
#endif


#ifdef IMPORTA_USANDO_FACELIST
		//preparo l'array "faceInfo"
			const u32 numElemPerTupla = vtxLayoutR.getNumElem();
			FastArray<u16> faceList;
			{
				faceList.setup (gos::get_scrap_allocator(), numIdx * numElemPerTupla);
				for (u32 i=0; i<numIdx; i++)
				{
					const u16 idx = idxBuffer[i];
					for (u32 t=0; t<numElemPerTupla; t++)
						faceList.append(idx);
				}
			}

			//preparo l'importer
			shape::ArraysImporter imp;
			imp.beginUsingFaceList (shape_desired_layout, faceList._queryTypedPointer(), faceList.get_num(), numElemPerTupla);
#endif




		for (u32 i=0; i<vtxLayoutR.getNumElem(); i++)
		{
			u32 ii;
			if (!availVtxChannel.getAccessorIndex (vtxLayoutR.getSemantic(i), vtxLayoutR.getIndex(i), vtxLayoutR.getFormat(i), &ii))
			{
				gos::logger::verbose ("Importer_glb::priv_parseMesh(%d) => file does not contains info for <%s, %d, %s>\n", index, shape::enumToString(vtxLayoutR.getSemantic(i)), vtxLayoutR.getIndex(i), utils::enumToString(vtxLayoutR.getFormat(i)));
			}
			else
			{
				switch (vtxLayoutR.getFormat(i))
				{
				default:
					DBGBREAK;
					break;

				case eDataFormat::_2f32:
					imp.addImportArray<vec2f> (accessorsList(ii).pData, i, vtxLayoutR.getSemantic(i), vtxLayoutR.getIndex(i), vtxLayoutR.getFormat(i));
					break;

				case eDataFormat::_3f32:
					imp.addImportArray<vec3f> (accessorsList(ii).pData, i, vtxLayoutR.getSemantic(i), vtxLayoutR.getIndex(i), vtxLayoutR.getFormat(i));
					break;
				}
			}
		}
		
		Shape myShape;
		if (!imp.end (shape_allocator, &myShape))
		{
			gos::logger::err ("Importer_glb::priv_parseMesh(%d) => error creating shape\n", index);
			return false;
		}
		shapeList.append(myShape);
		
		//il nome della shape e' il nome della mesh con appeso un indice
		if (1 == numPrimitive)
			sprintf_s (s, sizeof(s), "%s", meshName);
		else
			sprintf_s (s, sizeof(s), "%s_%03d", meshName, index);
		shapeNameList.append(s);
		

		//materiale
		const u32 material_index = prim->getOrDefaultAsU32 ("material", 0);

		//registro la primitiva nella mesh
		meshesList[meshNum].addShape (shapeList.get_num() -1, material_index);
	}

	return true;
}

//********************************************
bool Importer_glb::priv_parseImages (const gos::IniFileSection *sec)
{
	const u32 imageNum = imageList.get_num();
	imageList[imageNum].uri = NULL;

	if (!sec->get("name", imageList[imageNum].img_name, sizeof(imageList[imageNum].img_name)))
	{
		sprintf_s (imageList[imageNum].img_name, sizeof(imageList[imageNum].img_name), "noname_%04d", imageNum);
	}

	
	const u32 bufferView_index = sec->getOrDefaultAsU32 ("bufferView", u32MAX);
	if (u32MAX == bufferView_index)
	{
		//si tratta di un file esterno
		imageList[imageNum].size_in_glb_file = 0;
		imageList[imageNum].offset_in_glb_file = 0;

		char uri[512];
		if (!sec->get("uri", uri, sizeof(uri)))
		{
			gos::logger::err ("Importer_glb::priv_parseImages(%d) => missing parameter 'uri'\n", imageNum);
			return false;
		}
		imageList[imageNum].uri = gos::string::utf8::allocStr (localAllocator, uri);
	}
	else
	{
		//L'immagine e' dentro al file glb
		assert (bufferView_index < bufferViewList.get_num());
		imageList[imageNum].size_in_glb_file = bufferViewList(bufferView_index).len;
		imageList[imageNum].offset_in_glb_file = bufferViewList(bufferView_index).abs_offset_in_glb_file;
	}
	return true;
}

//********************************************
bool Importer_glb::priv_parseTextures (const gos::IniFileSection *sec)
{
	const u32 image_index = sec->getOrDefaultAsU32 ("source", u32MAX);
	if (u32MAX == image_index)
		return false;

	Result::sTexture tex_info;
	tex_info.image_index = image_index;
	tex_info.flag = 0;

	const u32 texture_index = proxyTextureList.get_num();

	const u32 N = uniqueTextureList.get_num();
	for (u32 i=0; i<N; i++)
	{
		if (uniqueTextureList(i).image_index == tex_info.image_index)
		{
			//questa texture referenzia una immagine che ho gia' usato per una texture in precedenza
			//In sostanza le 2 texture sono identiche, quindi rimappo questa in quella precedente
			proxyTextureList[texture_index].unique_texture_index = i;
			return true;
		}
	}

	uniqueTextureList.append(tex_info);
	proxyTextureList[texture_index].unique_texture_index = N;
	return true;
}

//********************************************
bool Importer_glb::priv_parseNodes (const gos::IniFileSection *sec)
{
	const u32 n = nodesList.get_num();
	nodesList[n].reset();
	nodesList[n].meshIndex = sec->getOrDefaultAsU32 ("mesh", u32MAX);

	if (sec->exists("name"))
		sec->get("name", nodesList[n].name, sizeof(nodesList[n].name));
	else
		sprintf_s (nodesList[n].name, sizeof(nodesList[n].name), "noname_%d", n);


	if (sec->exists ("matrix[0]"))
	{
		//NB: 2026-06-27
		//Essendo glTF right handed, la matrice qui e' probabilmente tutta da sistemare...
		//Nel caso in cui ci sia una quat/tr/scale separati (vedi else), le conversioni da RH a LH
		//gia' le faccio, ma nel caso di una matrice gia' composta, la vedo dura
		nodesList[n].localTRS(0,0) = sec->getOrDefaultAsF32 ("matrix[0]", 0);
		nodesList[n].localTRS(0,1) = sec->getOrDefaultAsF32 ("matrix[1]", 0);
		nodesList[n].localTRS(0,2) = sec->getOrDefaultAsF32 ("matrix[2]", 0);
		nodesList[n].localTRS(0,3) = sec->getOrDefaultAsF32 ("matrix[3]", 0);

		nodesList[n].localTRS(1,0) = sec->getOrDefaultAsF32 ("matrix[4]", 0);
		nodesList[n].localTRS(1,1) = sec->getOrDefaultAsF32 ("matrix[5]", 0);
		nodesList[n].localTRS(1,2) = sec->getOrDefaultAsF32 ("matrix[6]", 0);
		nodesList[n].localTRS(1,3) = sec->getOrDefaultAsF32 ("matrix[7]", 0);

		nodesList[n].localTRS(2,0) = sec->getOrDefaultAsF32 ("matrix[8]", 0);
		nodesList[n].localTRS(2,1) = sec->getOrDefaultAsF32 ("matrix[9]", 0);
		nodesList[n].localTRS(2,2) = sec->getOrDefaultAsF32 ("matrix[10]", 0);
		nodesList[n].localTRS(2,3) = sec->getOrDefaultAsF32 ("matrix[11]", 0);

		nodesList[n].localTRS(3,0) = sec->getOrDefaultAsF32 ("matrix[12]", 0);
		nodesList[n].localTRS(3,1) = sec->getOrDefaultAsF32 ("matrix[13]", 0);
		nodesList[n].localTRS(3,2) = sec->getOrDefaultAsF32 ("matrix[14]", 0);
		nodesList[n].localTRS(3,3) = sec->getOrDefaultAsF32 ("matrix[15]", 0);

		mat3x3f matRot;
		nodesList[n].localTRS.extractRotationMatrix(&matRot);
		nodesList[n].localRot.buildFromMatrix3x3(matRot);
	}
	else
	{
		vec3f v;
		Quat q;

		mat4x4f matT;
		v.set (0,0,0);
		if (sec->exists ("translation[0]"))
		{
			v.x = sec->getOrDefaultAsF32 ("translation[0]", 0);
			v.y = sec->getOrDefaultAsF32 ("translation[1]", 0);
			v.z = -sec->getOrDefaultAsF32 ("translation[2]", 0); //perche' gltf e' right handed
		}
		matT.buildTranslation (v);

		mat4x4f matS;
		v.set (1,1,1);
		if (sec->exists ("scale[0]"))
		{
			v.x = fabsf(sec->getOrDefaultAsF32 ("scale[0]", 1));
			v.y = fabsf(sec->getOrDefaultAsF32 ("scale[1]", 1));
			v.z = fabsf(sec->getOrDefaultAsF32 ("scale[2]", 1));
		}
		matS.buildScale (v);
		

		
		mat4x4f matR;
		if (sec->exists ("rotation[0]"))
		{
			gos::Quat quat_right_handed;
			quat_right_handed.x = sec->getOrDefaultAsF32 ("rotation[0]", 0);
			quat_right_handed.y = sec->getOrDefaultAsF32 ("rotation[1]", 0);
			quat_right_handed.z = sec->getOrDefaultAsF32 ("rotation[2]", 0);
			quat_right_handed.w = sec->getOrDefaultAsF32 ("rotation[3]", 1);
			quat_right_handed.normalize();

			//perche' gltf e' right handed...
			nodesList[n].localRot.x = -quat_right_handed.x;
			nodesList[n].localRot.y = -quat_right_handed.y;
			nodesList[n].localRot.z = -quat_right_handed.z;
			nodesList[n].localRot.w = quat_right_handed.w;
		}
		nodesList[n].localRot.toMatrix4x4 (&matR);

		nodesList[n].localTRS = matT * (matR * matS);
	}


	//vediamo se ha figli
	u32 index = 0;
	while (1)
	{
		char s[32];
		sprintf_s (s, sizeof(s), "children[%d]", index++);
		const u32 childIndex = sec->getOrDefaultAsU32 (s, u32MAX);
		if (u32MAX == childIndex)
			break;			
		nodesList[n].addChild (childIndex);
	}

	return true;
}

//********************************************
bool Importer_glb::priv_parseScene (const gos::IniFileSection *sec, Bone *me)
{
	me->reset();

	u32 index = 0;
	while (1)
	{
		char s[32];
		sprintf_s (s, sizeof(s), "nodes[%d]", index++);
		u32 nodeIndex = sec->getOrDefaultAsU32 (s, u32MAX);
		if (u32MAX == nodeIndex)
			break;

		//bo trovato un figlio
		Bone *bone = GOSNEW(localAllocator, Bone)();
		bone->reset();
		bone->nodeIndex = nodeIndex;

		me->addAsChild(bone);
	}

	//creo lo scheletro
	Bone *bone = me->firstChild;
	while (bone)
	{
		priv_resolveNodesHierarcy(bone);
		bone = bone->nextSibling;
	}

	return true;
}

//********************************************
bool Importer_glb::priv_parseMaterial (const gos::IniFileSection *sec)
{
	const u32 material_num = materialList.get_num();

	char name[256];
	if (!sec->get("name", name, sizeof(name)))
	{
		sprintf_s (name, sizeof(name), "mat_noname_%04d", material_num);
	}
	materialNameList.append (name);

	//material default
	materialList[material_num].reset();
	Result::sMaterial *mat = &materialList[material_num];


	gos::IniFileSection *pbr = sec->getSubsection("pbrMetallicRoughness");
	if (NULL != pbr)
	{
		mat->diffuse_col_RGBA_HDR[0] = pbr->getOrDefaultAsF32("baseColorFactor[0]", 1.0f);
		mat->diffuse_col_RGBA_HDR[1] = pbr->getOrDefaultAsF32("baseColorFactor[1]", 1.0f);
		mat->diffuse_col_RGBA_HDR[2] = pbr->getOrDefaultAsF32("baseColorFactor[2]", 1.0f);
		mat->diffuse_col_RGBA_HDR[3] = pbr->getOrDefaultAsF32("baseColorFactor[3]", 1.0f);

		mat->metallic_factor = pbr->getOrDefaultAsF32("metallicFactor", 0.0f);

		//diffuse texture
		gos::IniFileSection *sub = pbr->getSubsection("baseColorTexture");
		if (NULL != sub)
		{
			const u32 texture_index = sub->getOrDefaultAsU32("index", u32MAX);
			if (u32MAX != texture_index)
				mat->diffuse_texture_index = proxyTextureList(texture_index).unique_texture_index;
		}
	}

	//normal texture
	gos::IniFileSection *sub = sec->getSubsection("normalTexture");
	if (NULL != sub)
	{
		const u32 texture_index = sub->getOrDefaultAsU32("index", u32MAX);
		if (u32MAX != texture_index)
		{
			const u32 idx = proxyTextureList(texture_index).unique_texture_index;
			mat->normal_texture_index = idx;

			uniqueTextureList[idx].flag |= Result::sTexture::FLAG__IS_A_NORMAL_MAP;
		}
	}

	return true;
}

//********************************************
void Importer_glb::priv_resolveNodesHierarcy (Bone *me)
{
	assert (u32MAX != me->nodeIndex);

	const u32 ii = me->nodeIndex;
	for (u32 i=0; i<nodesList(ii).numChildren; i++)
	{
		Bone *bone = GOSNEW(localAllocator, Bone)();
		bone->reset();
		bone->nodeIndex = nodesList(ii).childrenList[i];
		me->addAsChild(bone);
	}

	Bone *bone = me->firstChild;
	while (bone)
	{
		priv_resolveNodesHierarcy(bone);
		bone = bone->nextSibling;
	}
}

//********************************************
void Importer_glb::priv_resolveSkeleton (Bone *rootBone)
{
	assert (NULL == rootBone->nextSibling);
	assert (u32MAX == rootBone->nodeIndex);

	Bone *b = rootBone->firstChild;
	while (b)
	{
		priv_resolveSkeletonChildren (b, rootBone);
		b = b->nextSibling;
	}
}

//********************************************
void Importer_glb::priv_resolveSkeletonChildren (Bone *me, const Bone *father)
{
	if (u32MAX != me->nodeIndex)
	{
		me->globalTRS = nodesList(me->nodeIndex).localTRS;
		me->globalRot = nodesList(me->nodeIndex).localRot;
	}
	
	//me->globalTRS = father->globalTRS * me->globalTRS;
	//me->globalRot = father->globalRot * me->globalRot;

	Bone *b = me->firstChild;
	while (b)
	{
		priv_resolveSkeletonChildren (b, me);
		b = b->nextSibling;
	}
}

//********************************************
void Importer_glb::priv_build_mesh_list (Bone *me, const gos::Skeleton *sk, gos::FastArray<Result::sMesh> *out_list, gos::Allocator *result_allocator)
{
	if (u32MAX != me->nodeIndex)
	{
		const u32 ii = nodesList(me->nodeIndex).meshIndex;
		if (u32MAX != ii)
		{
			const char *bone_name = nodesList(me->nodeIndex).name;

			gos::skeleton::Reader reader;
			reader.setup (sk);
			const u32 bone_index = reader.bone_get_index_by_name (bone_name);

			
			//il nodo di questa scena si applica alla mesh ii
			//La mesh ii a sua volta e' composta da n shapes
			for (u32 i=0; i<meshesList(ii).getNumShapes(); i++)
			{
				const u16 shape_index = (u16)meshesList(ii).getShapeIndex(i);
				const u16 material_index = (u16)meshesList(ii).getMaterialIndex(i);
				
				const u32 mesh_num = out_list->get_num();
				(*out_list)[mesh_num].shape_index = shape_index;
				(*out_list)[mesh_num].bone_index = bone_index;
				(*out_list)[mesh_num].shape_instance_index = 0;
				(*out_list)[mesh_num].material_index = material_index;
				(*out_list)[mesh_num].mesh_name = gos::string::utf8::allocStr (result_allocator, meshesList(ii).get_mesh_name());
			}
		}
	}

	Bone *b = me->firstChild;
	while (b)
	{
		priv_build_mesh_list (b, sk, out_list, result_allocator);
		b = b->nextSibling;
	}
}

//********************************************
bool Importer_glb::importFromFile (const char *filename, const VtxLayout &desiredLayout, gos::Allocator *result_allocatorIN, Result *out_results)
{
	u32 fsize;
	u8 *buffer = fs::file_load_in_memory (localAllocator, filename, &fsize);
	if (NULL == buffer)
	{
		logger::verbose ("Importer_glb::importFromFile(%s) => file not found\n", filename);
		return false;
	}

	const bool ret = importFromMemory (buffer, fsize, desiredLayout, result_allocatorIN, out_results);
	GOSFREE(localAllocator, buffer);
	return ret;
}

//********************************************
bool Importer_glb::importFromMemory (const u8 *buffer, u32 sizeof_buffer, const VtxLayout &shape_desired_layout, gos::Allocator *result_allocatorIN, Result *out_results)
{
	priv_free();
	timeStarted_msec = gos::get_time_since_start_msec();

	out_results->free();
	out_results->vtxLayot = shape_desired_layout;
	out_results->allocator = result_allocatorIN;

	if (sizeof_buffer < 20)
	{
		gos::logger::err ("Importer_glb::importFromMemory() => file size is too small\n");
		return false;
	}

	u32 ct = 0;

	sHeader header;
	header.magic = utils::bufferReadU32_LSB_MSB (&buffer[ct]); ct+=4;
	header.version = utils::bufferReadU32_LSB_MSB (&buffer[ct]); ct+=4;
	header.length = utils::bufferReadU32_LSB_MSB (&buffer[ct]); ct+=4;

	if (0x46546C67 != header.magic)
	{
		gos::logger::err ("Importer_glb::importFromMemory() => invalid file signature\n");
		return false;
	}

	if (0x02 != header.version)
	{
		gos::logger::err ("Importer_glb::importFromMemory() => unsupported .glb file version. Version is %d, supported version is 2\n", header.version);
		return false;
	}


	//il primo chunk e' sempre il JSON
	const u32 jsonChunkLen = utils::bufferReadU32_LSB_MSB (&buffer[ct]);
	{
		ct+=4;
		
		const u32 chunkType = utils::bufferReadU32_LSB_MSB (&buffer[ct]);
		ct+=4;
		if (0x4E4F534A != chunkType)
		{
			gos::logger::err ("Importer_glb::importFromMemory() => invalid chunk 0. It should be a JSON chunk\n");
			return false;
		}

		json = reinterpret_cast<const char*>(&buffer[ct]);
		ct+=jsonChunkLen;		
	}

	//il secondo blocco e' sempre un blocco bin
	const u32 binChunkLen = utils::bufferReadU32_LSB_MSB (&buffer[ct]);
	{
		ct+=4;
		
		const u32 chunkType = utils::bufferReadU32_LSB_MSB (&buffer[ct]);
		ct+=4;
		if (0x004E4942 != chunkType)
		{
			gos::logger::err ("Importer_glb::importFromMemory() => invalid chunk 1. It should be a BIN chunk\n");
			return false;
		}

		start_of_bin_in_file_glb = ct;
		bin = &buffer[ct];
		ct+=binChunkLen;		
	}

#ifdef GOS__glTF_SAVE_IMPORTED_INI_FILE
	{
		gos::File hFile;
		fs::file_open_forW (&hFile, "@w/debug_imported_glTF.json");
		fs::file_write (hFile, json, jsonChunkLen);
		fs::file_close (hFile);
	}
#endif


	gos::IniFile ini;
	if (!ini.fromJSon (json, jsonChunkLen))
	{
		gos::logger::err ("Importer_glb::importFromMemory() => unable to parse json block\n");
		return false;
	}
	
#ifdef GOS__glTF_SAVE_IMPORTED_INI_FILE
	ini.saveAs ("@w/debug_imported_glTF.ini");
#endif


	//verifichiamo la versione
	if (!ini.checkString ("asset.version", "2.0"))
	{
		gos::logger::err ("Importer_glb::importFromMemory() => unsupported version in asset.version\n");
		return false;
	}

	//recupero tutti i buffer view
	char s[512];
	u32 index = 0;
	{
		while (1)
		{
			sprintf_s (s, sizeof(s), "bufferViews[%d]", index);
			const gos::IniFileSection *sec = ini.getSubsection (s);
			if (NULL == sec)
				break;
			
			if (!priv_parseBufferView (sec, start_of_bin_in_file_glb))
			{
				gos::logger::err ("Importer_glb::importFromMemory() => error parsing 'bufferView[%d]\n", index);
				return false;
			}		
			++index;
		}
	}

	//recupero tutti gli accessor
	index = 0;
	{
		while (1)
		{
			sprintf_s (s, sizeof(s), "accessors[%d]", index);
			const gos::IniFileSection *sec = ini.getSubsection (s);
			if (NULL == sec)
				break;
			
			if (!priv_parseAccessor (sec))
			{
				gos::logger::err ("Importer_glb::importFromMemory() => error parsing 'accessors[%d]\n", index);
				return false;
			}		
			++index;
		}
	}



	//recupero le mesh
	index = 0;
	{
		while (1)
		{
			sprintf_s (s, sizeof(s), "meshes[%d]", index);
			const gos::IniFileSection *sec = ini.getSubsection (s);
			if (NULL == sec)
				break;
			
			if (!priv_parseMesh (sec, out_results->vtxLayot, out_results->allocator))
			{
				gos::logger::err ("Importer_glb::importFromMemory() => error parsing 'mesh[%d]\n", index);
				return false;
			}		
			++index;
		}

		//glTF e' right handed, devo convertire tutto
		for (u32 i=0; i<shapeList.get_num(); i++)
		{
			gos::Shape *myShape = &shapeList[i];
			shape::shapeRightHandedToLeftHanded (myShape);
		}
	}

	//recupero l'elenco di immagini
	index = 0;
	{
		while (1)
		{
			sprintf_s (s, sizeof(s), "images[%d]", index);
			const gos::IniFileSection *sec = ini.getSubsection (s);
			if (NULL == sec)
				break;
			
			if (!priv_parseImages (sec))
			{
				gos::logger::err ("Importer_glb::importFromMemory() => error parsing 'image[%d]\n", index);
				return false;
			}		
			++index;
		}
	}	

	//recupero l'elenco di texture
	index = 0;
	{
		while (1)
		{
			sprintf_s (s, sizeof(s), "textures[%d]", index);
			const gos::IniFileSection *sec = ini.getSubsection (s);
			if (NULL == sec)
				break;
			
			if (!priv_parseTextures (sec))
			{
				gos::logger::err ("Importer_glb::importFromMemory() => error parsing 'texture[%d]\n", index);
				return false;
			}		
			++index;
		}
	}		

	//parsing dei materiali
	index = 0;
	{
		while (1)
		{
			sprintf_s (s, sizeof(s), "materials[%d]", index);
			const gos::IniFileSection *sec = ini.getSubsection (s);
			if (NULL == sec)
				break;
			
			if (!priv_parseMaterial (sec))
			{
				gos::logger::err ("Importer_glb::importFromMemory() => error parsing 'material[%d]\n", index);
				return false;
			}		
			++index;
		}
	}	

	//parsing dei nodes
	index = 0;
	{
		while (1)
		{
			sprintf_s (s, sizeof(s), "nodes[%d]", index);
			const gos::IniFileSection *sec = ini.getSubsection (s);
			if (NULL == sec)
				break;
			
			if (!priv_parseNodes (sec))
			{
				gos::logger::err ("Importer_glb::importFromMemory() => error parsing 'nodes[%d]\n", index);
				return false;
			}		
			++index;
		}
	}	

	//analizzo la scena 0
	{
		const gos::IniFileSection *sec = ini.getSubsection ("scenes[0]");
		if (NULL == sec)
		{
			gos::logger::err ("Importer_glb::importFromMemory() => can't find scene[0]\n");
			return false;
		}

		if (!priv_parseScene (sec, &rootBone))
		{
			gos::logger::err ("Importer_glb::importFromMemory() => error parsing 'scene[0]\n");
			return false;
		}

		priv_resolveSkeleton (&rootBone);
	}

	//creo lo skeleton
	priv_build_gosSkeleton (out_results->allocator, &out_results->skeleton);


	//copio le images in out_result
	{
		const u32 num_images = imageList.get_num();
		if (num_images)
		{
			out_results->num_images = num_images;
			out_results->image_list = GOSALLOCT(Result::sImage*, out_results->allocator, sizeof(Result::sImage) * num_images);
			for (u32 i=0; i<num_images; i++)
			{
				memcpy (out_results->image_list[i].img_name, imageList(i).img_name, sizeof(imageList(i).img_name));
				if (NULL == imageList(i).uri)
					out_results->image_list[i].uri = NULL;
				else
					out_results->image_list[i].uri = gos::string::utf8::allocStr (out_results->allocator, imageList(i).uri);
				out_results->image_list[i].size_in_glb_file = imageList(i).size_in_glb_file;
				out_results->image_list[i].offset_in_glb_file = imageList(i).offset_in_glb_file;
			}
		}
	}

	//copio le textures in out_result
	{
		const u32 num_textures = uniqueTextureList.get_num();
		out_results->num_textures = num_textures;
		if (num_textures)
		{
			if (0 == num_textures)
			{
				out_results->texture_list = NULL;
			}
			else
			{
				const u32 size = sizeof(Result::sTexture) * num_textures;
				out_results->texture_list = GOSALLOCT(Result::sTexture*, out_results->allocator, size);
				memcpy (out_results->texture_list, uniqueTextureList._queryPointer(), size);
			}
		}
	}	


	//copio le shape in out_result
	{
		const u32 num_shape = shapeList.get_num();
		const u32 num_material = materialList.get_num();
		if (num_shape)
		{
			out_results->numShapes = num_shape;
			out_results->shapeList = GOSALLOCT(gos::Shape*, out_results->allocator, sizeof(gos::Shape) * num_shape);
			out_results->shapeNameList = GOSALLOCT(char**, out_results->allocator, sizeof(char*) * num_shape);
			memcpy (out_results->shapeList, shapeList._queryPointer(), sizeof(gos::Shape) * num_shape);
			for (u32 i = 0; i < num_shape; i++)
			{
				const u32 str_len = shapeNameList(i).length_in_byte();
				out_results->shapeNameList[i] = GOSALLOCT(char*, out_results->allocator, sizeof(char) * (str_len+1));
				if (str_len > 0)
					memcpy (out_results->shapeNameList[i], shapeNameList(i).get_buffer(), str_len);
				out_results->shapeNameList[i][str_len] = 0x00;
			}			


			out_results->num_material = num_material;
			if (num_material)
			{
				out_results->material_list = GOSALLOCT(Result::sMaterial*, out_results->allocator, sizeof(Result::sMaterial) * num_material);
				out_results->materialNameList = GOSALLOCT(char**, out_results->allocator, sizeof(char*) * num_material);

				memcpy (out_results->material_list, materialList._queryPointer(), sizeof(Result::sMaterial) * num_material);
				for (u32 i = 0; i < num_material; i++)
				{
					const u32 str_len = materialNameList(i).length_in_byte();
					out_results->materialNameList[i] = GOSALLOCT(char*, out_results->allocator, sizeof(char) * (str_len + 1));
					if (str_len > 0)
						memcpy (out_results->materialNameList[i], materialNameList(i).get_buffer(), str_len);
					out_results->materialNameList[i][str_len] = 0x00;
				}
			}

			//calcolo le mesh
			gos::FastArray<Result::sMesh> mesh_list (gos::get_scrap_allocator(), num_shape*2);
			priv_build_mesh_list (&rootBone, &out_results->skeleton, &mesh_list, out_results->allocator);

			const u32 num_mesh = mesh_list.get_num();
			out_results->num_mesh = num_mesh;
			out_results->mesh_list = GOSALLOCT(Result::sMesh*, out_results->allocator, sizeof(Result::sMesh) * num_mesh);
			for (u32 i=0; i<num_mesh; i++)
			{
				out_results->mesh_list[i] = mesh_list(i);
			}

			for (u32 i=0; i<num_shape; i++)
			{
				u16 instance_index = 0;
				for (u32 i2=0; i2<num_mesh; i2++)
				{
					if (out_results->mesh_list[i2].shape_index == i)
					{
						out_results->mesh_list[i2].shape_instance_index = instance_index;
						instance_index++;
					}
				}
			}

			mesh_list.unsetup();
			
		}
	}



#ifdef GOS__glTF_VERBOSE
	const f32 timeElapsed_msec = static_cast<f32>(gos::get_time_since_start_msec() - timeStarted_msec);
	gos::logger::verbose ("shape::Importer_glb() => time elapsed %.1f s\n\n", timeElapsed_msec / 1000.0f);

	priv_printStatistics();
	priv_printSkeleton();
#endif


	return true;
}


//********************************************
bool Importer_glb::priv_build_gosSkeleton (gos::Allocator *sk_allocator, gos::Skeleton *out) const
{
	gos::skeleton::Builder builder;

	//se root ha piu' di un figlio, allora devo creare una "root" al livello superiore
	if (NULL == rootBone.firstChild->nextSibling)
	{
		//root ha un solo figlio
		const char *name = nodesList(rootBone.firstChild->nodeIndex).name;

		gos::Bone *skRoot;
		const u32 skRootIndex = builder.begin (name, &skRoot);
		skRoot->matrix = rootBone.firstChild->globalTRS;

		priv_build_gosSkeleton_rec (builder, rootBone.firstChild, skRootIndex);
	}
	else
	{
		const u32 skRootIndex = builder.begin ("root", NULL);
		priv_build_gosSkeleton_rec (builder, &rootBone, skRootIndex);
	}
	return builder.end (sk_allocator, out);
}
void Importer_glb::priv_build_gosSkeleton_rec (gos::skeleton::Builder &builder, const Importer_glb::Bone *myBone, u32 skBoneIndex) const
{
	myBone = myBone->firstChild;
	while (myBone)
	{
		const char *myBone_name = nodesList(myBone->nodeIndex).name;

		gos::Bone *new_bone;
		const u32 new_bone_index = builder.addChildTo (skBoneIndex, myBone_name, &new_bone);
		new_bone->matrix = myBone->globalTRS;

		if (NULL != myBone->firstChild)
			priv_build_gosSkeleton_rec (builder, myBone, new_bone_index);
		
		myBone = myBone->nextSibling;
	}
}


//********************************************
void Importer_glb::priv_printStatistics() const
{
	logger::log (eTextColor::green, "===================================================\n");
	logger::log (eTextColor::green, "Importer_glb::printStatistics()\n");
	logger::inc_indent();

	const u32 numShapes = shapeList.get_num();
	logger::log ("num shapes: %d\n", numShapes);

	u32 totNumVtx = 0;
	u32 totNumIdx = 0;
	for (u32 i=0; i<numShapes; i++)
	{
		const u32 numVtx = shapeList.queryElem(i).numVtx;
		const u32 numIdx = shapeList.queryElem(i).numIdx;
		logger::log ("shape #%d,  vtx=%d, idx=%d, name=%s\n", i, numVtx, numIdx, shapeNameList(i).get_buffer());

		totNumVtx += numVtx;
		totNumIdx += numIdx;
	}

	logger::log ("\n");
	logger::log ("totalNumVtx=%d, totalNumIdx=%d\n", totNumVtx, totNumIdx);
	logger::dec_indent();
}

//********************************************
void Importer_glb::priv_printSkeleton() const
{
	logger::log (eTextColor::green, "===================================================\n");
	logger::log (eTextColor::green, "Importer_glb::print skeleton\n");
	logger::inc_indent();

	priv_printSkeleton_rec (rootBone.firstChild);

	logger::dec_indent();
}

void Importer_glb::priv_printSkeleton_rec(const Bone *bone) const
{
	while (NULL != bone)
	{
		const u32 nodeIndex = bone->nodeIndex;
		assert (nodeIndex < nodesList.get_num());
		logger::log ("name: %s", nodesList(nodeIndex).name);

		const u32 meshIndex = nodesList(nodeIndex).meshIndex;
		if (u32MAX != meshIndex)
		{
			logger::log (", mesh-index: %d (shapes: %d(mat=%d)", nodesList(nodeIndex).meshIndex, meshesList(meshIndex).getShapeIndex(0), meshesList(meshIndex).getMaterialIndex(0));
			for (u32 i=1; i< meshesList(meshIndex).getNumShapes(); i++)
				logger::log (", %d(mat=%d)", meshesList(meshIndex).getShapeIndex(i), meshesList(meshIndex).getMaterialIndex(i));
			logger::log (")");
		}
		logger::log ("\n");

		if (NULL != bone->firstChild)
		{
			logger::inc_indent();
			priv_printSkeleton_rec (bone->firstChild);
			logger::dec_indent();
		}

		bone = bone->nextSibling;
	}
}

