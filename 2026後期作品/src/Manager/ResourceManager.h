#pragma once
#include <map>
#include <string>
#include "Resource.h"

class ResourceManager
{

public:

	// リソース名
	enum class SRC
	{
		MDL_PLAYER,
		MDL_SWORD,
		MDL_SHIELD,
		MDL_GREAT_SWORD,
		MDL_AXE,
		MDL_ALTER,
		MDL_OGRE,
		MDL_WIZARD,
		MDL_POTION,
		MDL_GOLD,
		IMG_TITLE,
		IMG_TITLE_LOGO,
		IMG_CLEAR,
		IMG_CLEAR_LOGO,
		IMG_GAMEOVER,
		IMG_GAMEOVER_LOGO,
		IMG_HP,
		IMG_ENEMY_HP,
		IMG_HP_FRAME,
		IMG_SP,
		IMG_SP_FRAME,
		IMG_BUTTON_SELECT,
		IMG_START_BUTTON,
		IMG_SETTING_BUTTON,
		IMG_EXIT_BUTTON,
		IMG_MENUE_BUTTON,
		IMG_KEYCON_BUTTON,
		IMG_RE_TITLE_BUTTON,
		IMG_RE_GAME_BUTTON,
		IMG_RETRY_BUTTON,
		IMG_KEY_CONFIG_PAD,
		IMG_KEY_CONFIG_KEYBORD,
		MAIN_STAGE,
		MAIN_STAGE_COLLISION,
		FONT_LIGHT_NOVEL_POP,
		FONT_YASASHISA_GOSHIC
	};

	// 明示的にインステンスを生成する
	static void CreateInstance(void);

	// 静的インスタンスの取得
	static ResourceManager& GetInstance(void);

	// 初期化
	void Init(void);

	// 解放(シーン切替時に一旦解放)
	void Release(void);

	// リソースの完全破棄
	void Destroy(void);

	// リソースのロード
	const Resource& Load(SRC src);

	// リソースの複製ロード(モデル用)
	int LoadModelDuplicate(SRC src);

	// 外部アニメーションFBXの事前ロード（同一パスは1回のみ読み込み、Release時に解放）
	void PreloadAnimationModel(const std::string& path);

	// 事前ロード済みアニメーションFBXの取得（未ロードなら -1）
	int GetPreloadedAnimationModel(const std::string& path) const;

private:

	// 静的インスタンス
	static ResourceManager* instance_;

	// リソース管理の対象
	std::map<SRC, Resource*> resourcesMap_;

	// 読み込み済みリソース
	std::map<SRC, Resource*> loadedMap_;

	// 事前ロードしたアニメーションFBX（パス -> モデルハンドル）
	std::map<std::string, int> preloadedAnimModels_;

	Resource dummy_;

	// デフォルトコンストラクタをprivateにして、
	// 外部から生成できない様にする
	ResourceManager(void);
	ResourceManager(const ResourceManager& manager) = default;
	~ResourceManager(void) = default;

	// 内部ロード
	Resource& _Load(SRC src);

};
