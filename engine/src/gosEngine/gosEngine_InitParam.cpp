#include "gosEngine.h"

using namespace gos;

//**************************************
Engine::InitParam& Engine::InitParam::set_default()
{
	set_width(1024);
	set_height(768);
	set_font_size(18);
	priv_find_commonAsset_folder();
	return *this;
}

//**************************************
void Engine::InitParam::priv_find_commonAsset_folder() const
{
	//cerco 'common_assets' nella cartella dove risiede l'exe e poi nelle cartelle superiori per un max di N volte
	char rel_path[128];
	memset(rel_path, 0, sizeof(rel_path));
	for (u8 i=0; i<6; i++)
	{
		char s[1024];
		sprintf_s (s, sizeof(s), "%scommon_assets", rel_path);
		if (fs::folder_exists(s))
		{
			fs::add_alias ("@common", s, eAliasPathMode::relativeToAppFolder);
			return;
		}

		strcat_s(rel_path, sizeof(rel_path), "../");
	}

	DBGBREAK;
}