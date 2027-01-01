#include "gosAsset2Builder_model3d.h"
#include "gos.h"
#include "../gos/gosString.h"
#include "../gos/gosUtils.h"
#include "../gosAsset2Builder.h"
#include "../gos/gosBufferWriter.h"
#include "../gos/gosDataBlob.h"
#include "../assetFile//gosAssetFile_model3D.h"
#include "../gosGeom/gosGeomAABB3.h"

using namespace gos;
using namespace gos::asset2;


//************************************
Builder_model3d::Syntax1::Syntax1 () : BuilderInterface (eAssetType::model3d)
{
	localAllocator = gos::get_sys_heap_allocator();

	listof_shape_assetUID.setup (localAllocator, 64);
	listof_material_assetUID.setup (localAllocator, 64);
	listof_texture_assetUID.setup (localAllocator, 64);
    buildCtx.bAModelWasImported = false;
	listof_texture_rtName.setup (localAllocator, 256);
}

//************************************
Builder_model3d::Syntax1::~Syntax1 ()
{
}

//************************************
void Builder_model3d::Syntax1::initOnce (gos::GPU *gpuIN, BuilderList *builderListIN)
{
	builderList = builderListIN;
}

//************************************
bool Builder_model3d::Syntax1::priv_extractParams (DBContext &ctx, const UniqueUIDList *listof_UID_of_known_ini_file, const char *absFilename)
{
    //setto i default
    memset (&params, 0, sizeof(Params));

    //parse della section
    char s[1024];

    //import:src         e' mandatorio ed indica il nome del file .glb da importare
    if (!sec->get("import", s, sizeof(s)))
    {
        logger->log(eTextColor::red, "line %d => can't find param <import>\n", sec->getLineStarted());
        return false;
    }
    if (!asset2::Builder::makeABSPathFromFilename (ctx, logger, listof_UID_of_known_ini_file, absFilename, s, params.import_name, sizeof(params.import_name)))
        return false;


	//TODO: ai params vanno aggiunte le post op altrimenti due import con lo stesso modello ma diverse post op finiscono per avere la stessa signature


    return true;
}

//************************************
bool Builder_model3d::Syntax1::build_begin (DBContext &ctx, const UniqueUIDList *listof_UID_of_known_ini_file, const char *absFilename, UID uid_of_iniFileIN, const gos::IniFileSection *secIN)
{
	assert (false == buildCtx.bAModelWasImported);
    assert (ctx.is_valid());
	assert (NULL != secIN);
	
	uid_of_iniFile = uid_of_iniFileIN;
	sec = secIN;
	in__listof_UID_of_known_ini_file = listof_UID_of_known_ini_file;
	in__absFilename = absFilename;


	model3d_signatureUID.set_invalid();
	model3d_assetUID.set_invalid();
	skeleton_assetUID.set_invalid();
	listof_shape_assetUID.reset();
	listof_material_assetUID.reset();
	listof_texture_assetUID.reset();
	listof_texture_rtName.reset();
    
    //parse della sezione
    if (!priv_extractParams(ctx, listof_UID_of_known_ini_file, absFilename))
    {
        logger->log (eTextColor::red, "error parsing IniFileSection\n");
        return false;
    }

    //il parametro <import_name> indica una risorsa eResType::model_glb da cui io dipendo
    //La risorsa deve esistere nel DB
    if (!prot_needResource (ctx, listof_UID_of_known_ini_file, eResType::model_glb, params.import_name, &params.resource_file_glb))
    {
        logger->log (eTextColor::red, "resource [%s] '%s' not found in DB\n", asset2::enumToString(eResType::model_glb), params.import_name);
        return false;
    }     

    //questo file gosasset_d dipende dalla risorsa params.uid__resource_file_glb)
    if (!asset2::dependency_add_if_not_exists(ctx, uid_of_iniFile, params.resource_file_glb.resourceUID))
		return false;  


	//recupero il mio rtname
    memset (glb_rtname, 0, sizeof(glb_rtname));
    sec->get("__value", glb_rtname, sizeof(glb_rtname));


    return true;
}

//************************************
void Builder_model3d::Syntax1::build_end()
{
	if (buildCtx.bAModelWasImported)
	{
		buildCtx.bAModelWasImported = false;
		buildCtx.imported.free();
	}
}

//************************************
bool Builder_model3d::Syntax1::build_exe (DBContext &ctx, bool doCreateAnAssetFile, bool *out_bCallMeAgain, sBuildResult *out_result)
{
	assert (NULL != out_bCallMeAgain);
    assert (NULL != out_result);
	*out_bCallMeAgain = false;
    out_result->reset();


	if (!buildCtx.bAModelWasImported)
	{
		//e' la prima volta che si chiama build_exe()


		//All'uscita da questa fn:
		//  out_result->assetUID       			contiene l'assetUID di questo asset, gia' inserito nel DB
		//  out_result->signatureUID      		contiene la signatureUID a cui questo assetUID punta
		//  out_result->result                  vale <eBuildResult::just_built> se e' necessario creare fisicamente l'asset, altrimenti vale <eBuildResult::was_already_built>
		if (!prot_setupAsset (ctx, &params, sizeof(Params), uid_of_iniFile, sec, out_result))
			return false;

		//mi salvo UID del model3D
		model3d_signatureUID = out_result->signatureUID;
		model3d_assetUID = out_result->assetUID;

		//aggiungo le dipendenze di assetUID dalla risorsa model_glb
		if (!dependency_add (ctx, out_result->assetUID, params.resource_file_glb.resourceUID)) return false;



		//importo il modello glb e mi salvo il risultato
		{
			//vertex layout desiderato
			struct Vertex 
			{
				gos::vec3f  pos;
				gos::vec3f  normal;
				gos::vec2f  tutv0;
			};			
			gos::shape::VtxLayoutWriter writer(&buildCtx.vtxLayout);
			writer.begin()
				.addPos3(offsetof(Vertex, pos))
				.addNorm3(offsetof(Vertex, normal))
				.addTexCoord(offsetof(Vertex, tutv0))
			.end();

			Importer_glb imp;
			if (!imp.importFromFile (params.import_name, buildCtx.vtxLayout, gos::get_sys_heap_allocator(), &buildCtx.imported))
			{
				logger->log (eTextColor::red, "error importing model form %s\n", params.import_name);
				return false;        
			}
		}		


		buildCtx.bAModelWasImported = true;
		buildCtx.whatToBuild = eWhatToBuild::shapes;
		buildCtx.iToBuild = 0;
		*out_bCallMeAgain= true;


		//applico le trasformazioni se necessario
		return priv_apply_post_op();
	}
	else
	{
		//chiamate successive alla prima
		switch (buildCtx.whatToBuild)
		{
		default:
			DBGBREAK;
			return false;

		case eWhatToBuild::shapes:
			{
				if (!priv_build_shape(ctx, doCreateAnAssetFile, out_result))
					return false;

				buildCtx.iToBuild++;
				if (buildCtx.iToBuild < buildCtx.imported.numShapes)
				{
					*out_bCallMeAgain = true;
					return true;
				}

				//passo alla fase successiva
				buildCtx.whatToBuild = eWhatToBuild::skeleton;
				buildCtx.iToBuild = 0;
				*out_bCallMeAgain = true;
				return true;
			}
			break;

		case eWhatToBuild::skeleton:
			{
				if (skeleton::is_valid(buildCtx.imported.skeleton))
				{
					if (!priv_build_skeleton(ctx, doCreateAnAssetFile, out_result))
						return false;
				}
				
				//passo alla fase successiva
				buildCtx.whatToBuild = eWhatToBuild::texture;
				buildCtx.iToBuild = 0;
				*out_bCallMeAgain = true;
				return true;
			}
			break;

		case eWhatToBuild::texture:
			{
				if (buildCtx.imported.num_textures > 0)
				{
					if (!priv_build_texture(ctx, doCreateAnAssetFile, out_result))
						return false;

					buildCtx.iToBuild++;
					if (buildCtx.iToBuild < buildCtx.imported.num_textures)
					{
						*out_bCallMeAgain = true;
						return true;
					}
				}
				else
					out_result->result = eBuildResult::nothing_was_built;

				//passo alla fase successiva
				buildCtx.whatToBuild = eWhatToBuild::materials;
				buildCtx.iToBuild = 0;
				*out_bCallMeAgain = true;
				return true;
			}
			break;

		case eWhatToBuild::materials:
			{
				if (buildCtx.imported.num_material > 0)
				{
					if (!priv_build_material(ctx, doCreateAnAssetFile, out_result))
						return false;

					buildCtx.iToBuild++;
					if (buildCtx.iToBuild < buildCtx.imported.num_material)
					{
						*out_bCallMeAgain = true;
						return true;
					}
				}
				else
					out_result->result = eBuildResult::nothing_was_built;

				//passo alla fase successiva
				buildCtx.whatToBuild = eWhatToBuild::end;
				*out_bCallMeAgain = true;
				return true;
			}
			break;

		case eWhatToBuild::end:
			{
				//ho importato tutte le shape e anche lo skeletro, non c'e' altro da fare, ho finito
				*out_bCallMeAgain = false;
				out_result->result = eBuildResult::was_already_built;
				out_result->signatureUID = model3d_signatureUID;
				out_result->assetUID = model3d_assetUID;

				//a questo punto devo davvero creare il file dell'asset
				if (doCreateAnAssetFile)
				{
					char filenameDST[1024];
					signature_manufacture_fullFilename (ctx, model3d_signatureUID, filenameDST, sizeof(filenameDST));

					priv_print_report (filenameDST);

					AssetFile_model3D	assetFile;
					assetFile.begin (localAllocator);

					//skeleton
					if (skeleton_assetUID.is_valid())
						assetFile.skeleton_set (skeleton_assetUID);

					//shapes
					for (u32 i = 0; i < listof_shape_assetUID.get_num(); i++)
					{
						assetFile.shape_add (listof_shape_assetUID(i), buildCtx.imported.shapeNameList[i]);
					}

					//material
					for (u32 i = 0; i < listof_material_assetUID.get_num(); i++)
					{
						assetFile.material_add (listof_material_assetUID(i), buildCtx.imported.materialNameList[i]);
					}

					//meshes
					for (u32 i = 0; i < buildCtx.imported.num_mesh; i++)
					{
						const u32 shape_index = buildCtx.imported.mesh_list[i].shape_index;
						const u32 bone_index = buildCtx.imported.mesh_list[i].bone_index;
						
						u32 material_index = u32MAX;
						if (buildCtx.imported.num_material)
							material_index = buildCtx.imported.mesh_list[i].material_index;

						assetFile.mesh_add (shape_index, bone_index, material_index, buildCtx.imported.mesh_list[i].mesh_name );
					}

					return assetFile.save (filenameDST);
					
				}
			}
			return true;
		}
	}

	return false;
}


//************************************
bool Builder_model3d::Syntax1::priv_build_shape (DBContext &ctx, bool doCreateAnAssetFile, sBuildResult *out__shape_result)
{
	assert (buildCtx.bAModelWasImported);
	assert (buildCtx.whatToBuild == eWhatToBuild::shapes);
	assert (buildCtx.iToBuild < buildCtx.imported.numShapes);


    //All'uscita da questa fn:
    //  out__shape_result->assetUID				contiene l'assetUID di questo asset, gia' inserito nel DB
    //  out__shape_result->signatureUID			contiene la signatureUID a cui questo assetUID punta
    //  out__shape_result->result				vale <eBuildResult::just_built> se e' necessario creare fisicamente l'asset, altrimenti vale <eBuildResult::was_already_built>
	params.subresource_type = eAssetType::shape;
	params.subresource_index = buildCtx.iToBuild;

	char shape_rtName[256];
	sprintf_s (shape_rtName, sizeof(shape_rtName), "%s.%s", glb_rtname, buildCtx.imported.shapeNameList[buildCtx.iToBuild]);
	if (!prot_setupAsset_ex (ctx, params.subresource_type, &params, sizeof(Params), shape_rtName, uid_of_iniFile, sec->getLineStarted(), out__shape_result))
		return false;

	//aggiungo le dipendenze dell'asset shape dalla risorsa model_glb
	if (!dependency_add (ctx, out__shape_result->assetUID, params.resource_file_glb.resourceUID)) return false;

	listof_shape_assetUID.append (out__shape_result->assetUID);

	//il model3d che sto costruendo, dipende da questa shape
	if (!dependency_add (ctx, model3d_assetUID, out__shape_result->assetUID))		return false;

	if (doCreateAnAssetFile && eBuildResult::just_built == out__shape_result->result)
	{
		char filenameDST[1024];
		signature_manufacture_fullFilename (ctx, out__shape_result->signatureUID, filenameDST, sizeof(filenameDST));
		
		const u32 i = buildCtx.iToBuild;
		const u32 n = shape::serialize (&buildCtx.imported.shapeList[i], NULL, 0);
		u8 *p = GOSALLOCT(u8*, gos::get_scrap_allocator(), n);
		shape::serialize (&buildCtx.imported.shapeList[i], p, n);
		fs::file_save_buffer (filenameDST, p, n);
		GOSFREE(gos::get_scrap_allocator(), p);
	}

	return true;
}

//************************************
bool Builder_model3d::Syntax1::priv_build_skeleton (DBContext &ctx, bool doCreateAnAssetFile, sBuildResult *out__skeleton_result)
{
	assert (buildCtx.bAModelWasImported);
	assert (buildCtx.whatToBuild == eWhatToBuild::skeleton);
	assert (buildCtx.iToBuild == 0);


    //All'uscita da questa fn:
    //  out__skeleton_result->assetUID				contiene l'assetUID di questo asset, gia' inserito nel DB
    //  out__skeleton_result->signatureUID      	contiene la signatureUID a cui questo assetUID punta
    //  out__skeleton_result->result				vale <eBuildResult::just_built> se e' necessario creare fisicamente l'asset, altrimenti vale <eBuildResult::was_already_built>
	params.subresource_type = eAssetType::skeleton;
	params.subresource_index = buildCtx.iToBuild;

	char skeleton_rtName[256];
	sprintf_s (skeleton_rtName, sizeof(skeleton_rtName), "%s.skeleton%d", glb_rtname, buildCtx.iToBuild);
	if (!prot_setupAsset_ex (ctx, params.subresource_type, &params, sizeof(Params), skeleton_rtName, uid_of_iniFile, sec->getLineStarted(), out__skeleton_result))
		return false;

	//aggiungo le dipendenze dell'asset skeleton dalla risorsa model_glb
	if (!dependency_add (ctx, out__skeleton_result->assetUID, params.resource_file_glb.resourceUID)) return false;

	skeleton_assetUID = out__skeleton_result->assetUID;

	//il model3d che sto costruendo, dipende da questo skeleton
	if (!dependency_add (ctx, model3d_assetUID, out__skeleton_result->assetUID))		return false;


	if (doCreateAnAssetFile && eBuildResult::just_built == out__skeleton_result->result)
	{
		char filenameDST[1024];
		signature_manufacture_fullFilename (ctx, out__skeleton_result->signatureUID, filenameDST, sizeof(filenameDST));
		
		const u32 n = skeleton::serialize (buildCtx.imported.skeleton, NULL, 0);
		u8 *p = GOSALLOCT(u8*, gos::get_scrap_allocator(), n);
		skeleton::serialize (buildCtx.imported.skeleton, p, n);
		fs::file_save_buffer (filenameDST, p, n);
		GOSFREE(gos::get_scrap_allocator(), p);
	}

	return true;
}

//************************************
bool Builder_model3d::Syntax1::priv_build_texture (DBContext &ctx, bool doCreateAnAssetFile, sBuildResult *out__texture_result)
{
	assert (buildCtx.bAModelWasImported);
	assert (buildCtx.whatToBuild == eWhatToBuild::texture);
	assert (buildCtx.iToBuild < buildCtx.imported.num_textures);

	const Importer_glb::Result::sTexture *texture = &buildCtx.imported.texture_list[buildCtx.iToBuild];
	const Importer_glb::Result::sImage *img = &buildCtx.imported.image_list[texture->image_index];

	char texture_rtName[256];
	sprintf_s (texture_rtName, sizeof(texture_rtName), "%s.%s", glb_rtname, img->img_name);
	listof_texture_rtName.append (texture_rtName);

	//Creo una stringa che simula la ini-file di una texture
	gos::UTF8String def(gos::get_scrap_allocator(), 1024);
	def << "@tex2D: " << texture_rtName << "\n"
		<< "{\n";

	if (0 == img->size_in_glb_file)
	{
		def << "src: " << img->uri << "\n";
	}
	else
	{
		def << "src: " << params.import_name << ":" << img->offset_in_glb_file <<":" << img->size_in_glb_file << "\n";
	}
	

	if (0 != (texture->flag & Importer_glb::Result::sTexture::FLAG__IS_A_NORMAL_MAP))
	{
		//e' una normal map
		def << "srcColorSpace: RGB\n"		//non converto da sRGB a RGB
			<< "dstFmt: U8_RGBA\n";			
	}
	else
	{
		//e' una color map
		def << "srcColorSpace: sRGB\n"		//converto da sRGB a RGB
			<< "dstFmt: U8_RGBA\n";
	};
		
	def << "}\n\n";

	//creo e parso l'inifile derivante dalla stringa
	gos::IniFile temp_iniFile;
	temp_iniFile.setup (gos::get_scrap_allocator());
	temp_iniFile.parseFromMemory (def.getBuffer(), def.lengthInByte());
	const gos::IniFileSection *temp_section = temp_iniFile.getSubsectionByIndex(0);
	assert (NULL != temp_section);


	//buildo
	logger->log (eTextColor::grey, "  texture =>    ");
	asset2::BuilderInterface *builder = builderList->findBuilderByClassName ("tex2D");
	assert (NULL != builder);
	bool bBuildSuccess = false;
	builder->setLogger(logger);
	if (builder->build_begin(ctx, in__listof_UID_of_known_ini_file, in__absFilename, uid_of_iniFile, temp_section))
	{
		
		bool bContinue = true;
		while(bContinue)
		{
			bBuildSuccess = builder->build_exe (ctx, doCreateAnAssetFile, &bContinue, out__texture_result);
			if (!bBuildSuccess)
				break;
		}
		builder->build_end();			
	}
	if (!bBuildSuccess)
		return false;



	//aggiungo le dipendenze di questa texture dalla risorsa model_glb
	//NB: questa cosa l'ha gia' fatta il builder tex2D, non c'e' bisogno di rifarla
	//if (!dependency_add (ctx, out__texture_result->assetUID, params.resource_file_glb.resourceUID)) return false;

	listof_texture_assetUID.append (out__texture_result->assetUID);

	//il model3d che sto costruendo, dipende da questa texture
	if (!dependency_add (ctx, model3d_assetUID, out__texture_result->assetUID))						return false;

	return true;
}


//************************************
bool Builder_model3d::Syntax1::priv_build_material (DBContext &ctx, bool doCreateAnAssetFile, sBuildResult *out__material_result)
{
	assert (buildCtx.bAModelWasImported);
	assert (buildCtx.whatToBuild == eWhatToBuild::materials);
	assert (buildCtx.iToBuild < buildCtx.imported.num_material);

	char material_rtName[256];
	sprintf_s (material_rtName, sizeof(material_rtName), "%s.%s", glb_rtname, buildCtx.imported.materialNameList[buildCtx.iToBuild]);

	//Creo una stringa che simula la ini-file di un normale materialPBR
	const Importer_glb::Result::sMaterial *mat = &buildCtx.imported.material_list[buildCtx.iToBuild];
	gos::UTF8String def(gos::get_scrap_allocator(), 1024);
	def << "@materialPBR: " << material_rtName << "\n"
		<< "{\n"
			<< "diffuse_col_RGBA_HDR: " << mat->diffuse_col_RGBA_HDR[0] << ", " << mat->diffuse_col_RGBA_HDR[1] << ", " << mat->diffuse_col_RGBA_HDR[2] << ", " << mat->diffuse_col_RGBA_HDR[3] << "\n"
			<< "metallic_factor: " << mat->metallic_factor << "\n";

	{
		u32 tex_index = mat->diffuse_texture_index;
		if (u32MAX != tex_index)
		{
			if (!listof_texture_assetUID(tex_index).is_invalid())
			{
				def << "diffuse_texture: " <<  listof_texture_rtName(tex_index) << "\n";
			}
		}

		tex_index = mat->normal_texture_index;
		if (u32MAX != tex_index)
		{
			if (!listof_texture_assetUID(tex_index).is_invalid())
			{
				def << "normal_texture: " <<  listof_texture_rtName(tex_index) << "\n";
			}
		}
	}

	def << "}\n\n";

	//creo e parso l'inifile derivante dalla stringa
	gos::IniFile temp_iniFile;
	temp_iniFile.setup (gos::get_scrap_allocator());
	temp_iniFile.parseFromMemory (def.getBuffer(), def.lengthInByte());
	const gos::IniFileSection *temp_section = temp_iniFile.getSubsectionByIndex(0);
	assert (NULL != temp_section);


	//buildo
	logger->log (eTextColor::grey, "  materialPBR =>    ");
	asset2::BuilderInterface *builder = builderList->findBuilderByClassName ("materialPBR");
	assert (NULL != builder);
	bool bBuildSuccess = false;
	builder->setLogger(logger);
	if (builder->build_begin(ctx, in__listof_UID_of_known_ini_file, in__absFilename, uid_of_iniFile, temp_section))
	{
		bool bContinue = true;
		while(bContinue)
		{
			bBuildSuccess = builder->build_exe (ctx, doCreateAnAssetFile, &bContinue, out__material_result);
			if (!bBuildSuccess)
				break;
		}
		builder->build_end();			
	}
	if (!bBuildSuccess)
		return false;



	//aggiungo le dipendenze di questo Material dalla risorsa model_glb
	if (!dependency_add (ctx, out__material_result->assetUID, params.resource_file_glb.resourceUID)) return false;

	listof_material_assetUID.append (out__material_result->assetUID);

	//il model3d che sto costruendo, dipende da questo material
	if (!dependency_add (ctx, model3d_assetUID, out__material_result->assetUID))						return false;

	return true;
}

//************************************
void Builder_model3d::Syntax1::priv_print_report(const char *filenameDST) const
{
	gos::UTF8String out;
	out.prealloc (1024);
	
	out << "src: " << params.import_name << "\n";

	out << "\n\n============= VTX LAYOUT ==============\n";
	{
		out << "offset | format    | semantic   | index\n"
			<< "---------------------------------------\n";
		gos::shape::VtxLayoutReader vtxR(&buildCtx.vtxLayout);
		for (u32 i=0; i<vtxR.getNumElem(); i++)
		{
			out << STRFMT("% 6d", vtxR.getOffset(i))
				<< " | " << STRFMT("%-9s", gos::utils::enumToString(vtxR.getFormat(i)))
				<< " | " << STRFMT("%-10s", shape::enumToString(vtxR.getSemantic(i)))
				<< " | " << vtxR.getIndex(i)
				<< "\n";
		}
	}

	out << "\n\n=============================== SHAPE =====================================\n";
	{
		out << "#   | num-vertex | num-index | bbox                                  | name\n"
			<< "---------------------------------------------------------------------------\n";
		for (u32 i=0; i<buildCtx.imported.numShapes; i++)
		{
			vec3f vmin, vmax;
			shape::shapeCalcAABB (&buildCtx.imported.shapeList[i], &vmin, &vmax);

			out << STRFMT("%03d", i)
				<< " | " << STRFMT("% 10d", buildCtx.imported.shapeList[i].numVtx)
				<< " | " << STRFMT("% 9d", buildCtx.imported.shapeList[i].numIdx)
				<< " | (" << STRFMT("%.02f, %.02f, %.02f", vmin.x, vmin.y, vmin.z) << ") (" << STRFMT("%.02f, %.02f, %.02f", vmax.x, vmax.y, vmax.z) << ")"
				<< " | " << buildCtx.imported.shapeNameList[i]
				<< "\n";
		}
	}

	out << "\n\n======== SKELETON ==========\n";
	{
		skeleton::debug__print (buildCtx.imported.skeleton, out);
	}

	out << "\n\n=============================== MATERIALS =====================================\n";
	{
		out << "#   | name | diffuse color HDR | diffuse-tex | normal-tex\n"
			<< "---------------------------------------------------------------------------\n";
		for (u32 i=0; i<buildCtx.imported.num_material; i++)
		{
			const Importer_glb::Result::sMaterial *mat = &buildCtx.imported.material_list[i];
			out << STRFMT("%03d", i)
				<< " | " << buildCtx.imported.materialNameList[i]
				<< " | " << STRFMT("%.02f, %.02f, %.02f, %.02f", mat->diffuse_col_RGBA_HDR[0], mat->diffuse_col_RGBA_HDR[1], mat->diffuse_col_RGBA_HDR[2], mat->diffuse_col_RGBA_HDR[3]);
		
			u32 tex_index = mat->diffuse_texture_index;
			if (u32MAX == tex_index)
				out << " | none";
			else
				out << " | " << listof_texture_rtName(tex_index);
				
			tex_index = mat->normal_texture_index;
			if (u32MAX == tex_index)
				out << " | none";
			else
				out << " | " << listof_texture_rtName(tex_index);
				
			out << "\n";
		}
	}	

	out << "\n\n======== GOS-MODEL ==========\n";
	out << "@model3d: " << glb_rtname << "\n"
		<< "{\n";

	//shape
	for (u32 i = 0; i < buildCtx.imported.numShapes; i++)
	{
		out << "\t[shape]: " << glb_rtname << "." << buildCtx.imported.shapeNameList[i] << " as " << buildCtx.imported.shapeNameList[i] << "\n";
	}

	//skeleton
	out << "\n";
	out << "\tskeleton: " << glb_rtname << "\n";

	//mesh
	out << "\n";
	out << "\t//[mesh]: <mesh-name>; <my-shape-name>; <my-material-name>; <bone-name>; <local-transform-matrix3x3>\n";
	for (u32 i = 0; i < buildCtx.imported.num_mesh; i++)
	{
		const u32 shape_index = buildCtx.imported.mesh_list[i].shape_index;
		const u32 bone_index = buildCtx.imported.mesh_list[i].bone_index;
		const u32 material_index = buildCtx.imported.mesh_list[i].material_index;
		const char *shape_name = buildCtx.imported.shapeNameList[shape_index];
		const char *mesh_name = buildCtx.imported.mesh_list[i].mesh_name;
		
		skeleton::Reader skr;
		skr.setup (&buildCtx.imported.skeleton);
		//const gos::Bone *bone = skr.bone_get_by_index(bone_index);
		const char *bone_name = skr.name_get_by_index (bone_index);
		
		out << "\t[mesh]: " 
			<< "\"" << mesh_name << "\"; "
			<< "\"" << shape_name << "\"; ";
		if (buildCtx.imported.num_material)
			out << "\"" << buildCtx.imported.materialNameList[material_index] << "\"";
		else
			out << "\"default-material\"";
		out << "; \"" << bone_name << "\"; identity\n";
	}
	
	out << "}\n\n";
		


	char s[1024];
	sprintf_s (s, sizeof(s), "%s.%s.txt", filenameDST, glb_rtname);
	fs::file_save_buffer (s, out.getBuffer(), out.lengthInByte());
}	

//************************************
bool Builder_model3d::Syntax1::priv_apply_post_op()
{
	char post_op[4096];
	if (!sec->get ("post_op", post_op, sizeof(post_op)))
		return true;

	string::utf8::StringListParser sp;
	string::utf8::StringListParser sp_params;
	sp.toStart (post_op, ';');

	
	geom::AABB3 aabb;
	char op[256];
	while (sp.next(op, sizeof(op)))
	{
		char command[128];
		sp_params.toStart (op, ',');
		if (!sp_params.next(command, sizeof(command)))
			continue;

		if (string::utf8::areEqual(command, "uniform-resize-x", true))
		{
			f32 s;
			if (!sp_params.extract_f32 (&s))	{ logger->log (eTextColor::red, "line %d, parsing [%s] => missing param\n", sec->getLineStarted(), op); return false; }

			buildCtx.imported.calc_AABB (&aabb);
			s /= aabb.calcDimX();
			buildCtx.imported.scale (vec3f(s, s, s));
		}
		else if (string::utf8::areEqual(command, "uniform-resize-y", true))
		{
			f32 s;
			if (!sp_params.extract_f32 (&s))	{ logger->log (eTextColor::red, "line %d, parsing [%s] => missing param\n", sec->getLineStarted(), op); return false; }

			buildCtx.imported.calc_AABB (&aabb);
			s /= aabb.calcDimY();
			buildCtx.imported.scale (vec3f(s, s, s));
		}
		else if (string::utf8::areEqual(command, "uniform-resize-z", true))
		{
			f32 s;
			if (!sp_params.extract_f32 (&s))	{ logger->log (eTextColor::red, "line %d, parsing [%s] => missing param\n", sec->getLineStarted(), op); return false; }

			buildCtx.imported.calc_AABB (&aabb);
			s /= aabb.calcDimZ();
			buildCtx.imported.scale (vec3f(s, s, s));
		}
		else if (string::utf8::areEqual(command, "center-at", true))
		{
			vec3f dst;
			if (!sp_params.extract_vec3f (&dst))	{ logger->log (eTextColor::red, "line %d, parsing [%s] => missing param\n", sec->getLineStarted(), op); return false; }
			
			vec3f aabb_center;
			buildCtx.imported.calc_AABB (&aabb);
			aabb.calcCenter(&aabb_center);
			buildCtx.imported.translate (dst - aabb_center);
		}
		else if (string::utf8::areEqual(command, "top-center-at", true))
		{
			vec3f dst;
			if (!sp_params.extract_vec3f (&dst))	{ logger->log (eTextColor::red, "line %d, parsing [%s] => missing param\n", sec->getLineStarted(), op); return false; }
			
			vec3f aabb_center;
			buildCtx.imported.calc_AABB (&aabb);
			aabb.calcCenter(&aabb_center);

			aabb_center.y += (aabb.calcDimY() * 0.5f);
			vec3f tr = dst - aabb_center;
			buildCtx.imported.translate (tr);
		}
		else if (string::utf8::areEqual(command, "bottom-center-at", true))
		{
			vec3f dst;
			if (!sp_params.extract_vec3f (&dst))	{ logger->log (eTextColor::red, "line %d, parsing [%s] => missing param\n", sec->getLineStarted(), op); return false; }
			
			vec3f aabb_center;
			buildCtx.imported.calc_AABB (&aabb);
			aabb.calcCenter(&aabb_center);

			aabb_center.y -= (aabb.calcDimY() * 0.5f);
			vec3f tr = dst - aabb_center;
			buildCtx.imported.translate (tr);
		}
		else if (string::utf8::areEqual(command, "top-bottom-left-corner-at", true))
		{
			vec3f dst;
			if (!sp_params.extract_vec3f (&dst))	{ logger->log (eTextColor::red, "line %d, parsing [%s] => missing param\n", sec->getLineStarted(), op); return false; }
			
			vec3f aabb_center;
			buildCtx.imported.calc_AABB (&aabb);
			aabb.calcCenter(&aabb_center);

			aabb_center.y += (aabb.calcDimY() * 0.5f);
			aabb_center.x -= (aabb.calcDimX() * 0.5f);
			aabb_center.z -= (aabb.calcDimZ() * 0.5f);
			vec3f tr = dst - aabb_center;
			buildCtx.imported.translate (tr);
		}
		else if (string::utf8::areEqual(command, "bottom-bottom-left-corner-at", true))
		{
			vec3f dst;
			if (!sp_params.extract_vec3f (&dst))	{ logger->log (eTextColor::red, "line %d, parsing [%s] => missing param\n", sec->getLineStarted(), op); return false; }
			
			vec3f aabb_center;
			buildCtx.imported.calc_AABB (&aabb);
			aabb.calcCenter(&aabb_center);

			aabb_center.y -= (aabb.calcDimY() * 0.5f);
			aabb_center.x -= (aabb.calcDimX() * 0.5f);
			aabb_center.z -= (aabb.calcDimZ() * 0.5f);
			vec3f tr = dst - aabb_center;
			buildCtx.imported.translate (tr);
		}		
		else if (string::utf8::areEqual(command, "skeleton-resolve", true))
		{
			buildCtx.imported.skeleton_resolve ();
		}
		else
		{
			logger->log (eTextColor::red, "line %d, invalid operation: %s\n", sec->getLineStarted(), command);
			return false;        
		}		
	}



	return true;
}