#include <DxLib.h>
#include "../Application.h"
#include "Resource.h"
#include "ResourceManager.h"

ResourceManager* ResourceManager::instance_ = nullptr;

void ResourceManager::CreateInstance(void)
{
	if (instance_ == nullptr)
	{
		instance_ = new ResourceManager();
	}
	instance_->Init();
}

ResourceManager& ResourceManager::GetInstance(void)
{
	return *instance_;
}

void ResourceManager::Init(void)
{

	// 推奨しませんが、どうしても使いたい方は
	using RES = Resource;
	using RES_T = RES::TYPE;
	static std::string PATH_IMG = Application::PATH_IMAGE;
	static std::string PATH_MDL = Application::PATH_MODEL;
	static std::string PATH_EFF = Application::PATH_EFFECT;
	static std::string PATH_FONT = Application::PATH_FONT;

	Resource* res;

	// タイトル画像
	res = new RES(RES_T::IMG, PATH_IMG + "title.png");
	resourcesMap_.emplace(SRC::IMG_TITLE, res);
	res = new RES(RES_T::IMG, PATH_IMG + "titleLogo.png");
	resourcesMap_.emplace(SRC::IMG_TITLE_LOGO, res);		
	res = new RES(RES_T::IMG, PATH_IMG + "Clear.png");
	resourcesMap_.emplace(SRC::IMG_CLEAR, res);
	res = new RES(RES_T::IMG, PATH_IMG + "ClearLogo.png");
	resourcesMap_.emplace(SRC::IMG_CLEAR_LOGO, res);
	res = new RES(RES_T::IMG, PATH_IMG + "GameOver.png");
	resourcesMap_.emplace(SRC::IMG_GAMEOVER, res);
	res = new RES(RES_T::IMG, PATH_IMG + "GameOverLogo.png");
	resourcesMap_.emplace(SRC::IMG_GAMEOVER_LOGO, res);

	res = new RES(RES_T::IMG, PATH_IMG + "HP.png");
	resourcesMap_.emplace(SRC::IMG_HP, res);
	res = new RES(RES_T::IMG, PATH_IMG + "EnemyHP.png");
	resourcesMap_.emplace(SRC::IMG_ENEMY_HP, res);
	res = new RES(RES_T::IMG, PATH_IMG + "HPFrame.png");
	resourcesMap_.emplace(SRC::IMG_HP_FRAME, res);
	res = new RES(RES_T::IMG, PATH_IMG + "SPBar.png");
	resourcesMap_.emplace(SRC::IMG_SP, res);
	res = new RES(RES_T::IMG, PATH_IMG + "SPFrame.png");
	resourcesMap_.emplace(SRC::IMG_SP_FRAME, res);

	res = new RES(RES_T::IMG, PATH_IMG + "buttonSelect.png");
	resourcesMap_.emplace(SRC::IMG_BUTTON_SELECT, res);
	res = new RES(RES_T::IMG, PATH_IMG + "startButton.png");
	resourcesMap_.emplace(SRC::IMG_START_BUTTON, res);
	res = new RES(RES_T::IMG, PATH_IMG + "settingButton.png");
	resourcesMap_.emplace(SRC::IMG_SETTING_BUTTON, res);
	res = new RES(RES_T::IMG, PATH_IMG + "exitButton.png");
	resourcesMap_.emplace(SRC::IMG_EXIT_BUTTON, res);
	res = new RES(RES_T::IMG, PATH_IMG + "menueButton.png");
	resourcesMap_.emplace(SRC::IMG_MENUE_BUTTON, res);
	res = new RES(RES_T::IMG, PATH_IMG + "keyConfig.png");
	resourcesMap_.emplace(SRC::IMG_KEYCON_BUTTON, res);
	res = new RES(RES_T::IMG, PATH_IMG + "reTitleButton.png");
	resourcesMap_.emplace(SRC::IMG_RE_TITLE_BUTTON, res);
	res = new RES(RES_T::IMG, PATH_IMG + "reGameButton.png");
	resourcesMap_.emplace(SRC::IMG_RE_GAME_BUTTON, res);
	res = new RES(RES_T::IMG, PATH_IMG + "retryButton.png");
	resourcesMap_.emplace(SRC::IMG_RETRY_BUTTON, res);
		
	res = new RES(RES_T::IMG, PATH_IMG + "KeyConfig_Pad.png");
	resourcesMap_.emplace(SRC::IMG_KEY_CONFIG_PAD, res);
	res = new RES(RES_T::IMG, PATH_IMG + "KeyConfig_KeyBord.png");
	resourcesMap_.emplace(SRC::IMG_KEY_CONFIG_KEYBORD, res);

	// プレイヤー
	res = new RES(RES_T::MODEL, PATH_MDL + "Charactor/Player/player.mv1");
	resourcesMap_.emplace(SRC::MDL_PLAYER, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Charactor/Weapon/sword.mv1");
	resourcesMap_.emplace(SRC::MDL_SWORD, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Charactor/Weapon/shield.mv1");
	resourcesMap_.emplace(SRC::MDL_SHIELD, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Charactor/Weapon/greatSword/GreatSword.mv1");
	resourcesMap_.emplace(SRC::MDL_GREAT_SWORD, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Charactor/Weapon/Axe/Axe.mv1");
	resourcesMap_.emplace(SRC::MDL_AXE, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Charactor/Enemy/Alter/alter2.mv1");
	resourcesMap_.emplace(SRC::MDL_ALTER, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Charactor/Enemy/Ogre/ogre.mv1");
	resourcesMap_.emplace(SRC::MDL_OGRE, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Charactor/Enemy/Wizard/wizard.mv1");
	resourcesMap_.emplace(SRC::MDL_WIZARD, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Charactor/Item/Top.mv1");
	resourcesMap_.emplace(SRC::MDL_POTION, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Charactor/Item/Gold.mv1");
	resourcesMap_.emplace(SRC::MDL_GOLD, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Stage/dungeon/dungeonCol.mv1");
	resourcesMap_.emplace(SRC::MAIN_STAGE_COLLISION, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Stage/dungeon/dungeon.mv1");
	resourcesMap_.emplace(SRC::MAIN_STAGE, res);

	/*res = new RES(RES_T::MODEL, PATH_MDL + "Stage/MainPlanet.mv1");
	resourcesMap_.emplace(SRC::MAIN_STAGE_COLLISION, res);

	res = new RES(RES_T::MODEL, PATH_MDL + "Stage/MainPlanet.mv1");
	resourcesMap_.emplace(SRC::MAIN_STAGE, res);*/

	res = new RES(RES_T::FONT, PATH_FONT + "LightNovelPOPv2.otf");

	res = new RES(
		RES_T::FONT,
		PATH_FONT + "LightNovelPOPv2.otf", // 実際のファイルパス
		"ラノベPOP v2",           // フォントの登録ファミリー名
		24, 3, DX_FONTTYPE_ANTIALIASING);
	resourcesMap_.emplace(SRC::FONT_LIGHT_NOVEL_POP, res);

	res = new RES(RES_T::FONT, PATH_FONT + "YasashisaGothicBold-V2.otf");

	res = new RES(
		RES_T::FONT,
		PATH_FONT + "YasashisaGothicBold-V2.otf", // 実際のファイルパス
		"やさしさゴシックボールドV2",           // フォントの登録ファミリー名
		24, 3, DX_FONTTYPE_ANTIALIASING);
	resourcesMap_.emplace(SRC::FONT_YASASHISA_GOSHIC, res);

	//res = new RES(RES_T::FONT, PATH_FONT + "Kinkakuji-Normal.ttf");

	//res = new RES(
	//	RES_T::FONT,
	//	PATH_FONT + "Kinkakuji-Normal.ttf", // 実際のファイルパス
	//	"金畫字 Normal",           // フォントの登録ファミリー名
	//	24, 3, DX_FONTTYPE_ANTIALIASING);
	//resourcesMap_.emplace(SRC::FONT_LIGHT_NOVEL_POP, res);
}

void ResourceManager::Release(void)
{
	for (auto& p : loadedMap_)
	{
		if (p.second != nullptr)
		{
			p.second->Release();
		}
	}
	loadedMap_.clear();

	for (auto& pair : preloadedAnimModels_)
	{
		if (pair.second != -1)
		{
			MV1DeleteModel(pair.second);
		}
	}
	preloadedAnimModels_.clear();
}

void ResourceManager::Destroy(void)
{
	loadedMap_.clear();

	for (auto& res : resourcesMap_)
	{
		if (res.second != nullptr)
		{
			res.second->Release();
			delete res.second;
			res.second = nullptr;
		}
	}
	resourcesMap_.clear();

	delete instance_;
	instance_ = nullptr;
}

const Resource& ResourceManager::Load(SRC src)
{
	const Resource& res = _Load(src);
	if (res.type_ == Resource::TYPE::NONE)
	{
		return dummy_;
	}
	return res;
}

int ResourceManager::LoadModelDuplicate(SRC src)
{
	Resource& res = _Load(src);
	if (res.type_ == Resource::TYPE::NONE)
	{
		return -1;
	}

	int duId = MV1DuplicateModel(res.handleId_);
	res.duplicateModelIds_.push_back(duId);

	return duId;
}

ResourceManager::ResourceManager(void)
{
}

Resource& ResourceManager::_Load(SRC src)
{

	const auto& lPair = loadedMap_.find(src);
	if (lPair != loadedMap_.end() && lPair->second != nullptr)
	{
		return *lPair->second;
	}

	const auto& rPair = resourcesMap_.find(src);
	if (rPair == resourcesMap_.end() || rPair->second == nullptr)
	{
		return dummy_;
	}

	rPair->second->Load();
	loadedMap_[src] = rPair->second;

	return *rPair->second;
}

void ResourceManager::PreloadAnimationModel(const std::string& path)
{
	if (path.empty())
	{
		return;
	}

	if (preloadedAnimModels_.find(path) != preloadedAnimModels_.end())
	{
		return;
	}

	int handle = MV1LoadModel(path.c_str());
	preloadedAnimModels_[path] = handle;
}

int ResourceManager::GetPreloadedAnimationModel(const std::string& path) const
{
	auto it = preloadedAnimModels_.find(path);
	if (it == preloadedAnimModels_.end())
	{
		return -1;
	}
	return it->second;
}