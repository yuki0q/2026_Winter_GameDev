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


//	res = new RES(RES_T::FONT, PATH_FONT + "WanpakuRuikaMonoSeikyo-04.TTF");

	//res = new RES(
	//	RES_T::FONT,
	//	PATH_FONT + "WanpakuRuikaMonoSeikyo-04.TTF", // 実際のファイルパス
	//	"わんぱくルイカ等幅清音教漢-０４",           // フォントの登録ファミリー名
	//	24, 3, DX_FONTTYPE_ANTIALIASING);
	//resourcesMap_.emplace(SRC::FONT_1, res);
}

void ResourceManager::Release(void)
{
	for (auto& p : loadedMap_)
	{
		p.second.Release();
	}

	loadedMap_.clear();
}

void ResourceManager::Destroy(void)
{
	Release();
	for (auto& res : resourcesMap_)
	{
		res.second->Release();
		delete res.second;
	}
	resourcesMap_.clear();
	delete instance_;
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

	// ロード済みチェック
	const auto& lPair = loadedMap_.find(src);
	if (lPair != loadedMap_.end())
	{
		return *resourcesMap_.find(src)->second;
	}

	// リソース登録チェック
	const auto& rPair = resourcesMap_.find(src);
	if (rPair == resourcesMap_.end())
	{
		// 登録されていない
		return dummy_;
	}

	// ロード処理
	rPair->second->Load();

	// 念のためコピーコンストラクタ
	loadedMap_.emplace(src, *rPair->second);

	return *rPair->second;

}
