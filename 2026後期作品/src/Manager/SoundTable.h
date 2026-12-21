#pragma once
#include <string>
#include <unordered_map>

// サウンドID
enum class SoundID
{
	BGM_TITLE,
	BGM_CLEAR,
	BGM_GAMEOVER,

	// 共通でビルド時に読み込む
	SE_CARSOL_MOVE,
	SE_BUTTON_PUSH,
	SE_CANCEL,
	SE_WINDOW,


	// ゲームシーン
	BGM_GAME,
	BGM_BATTLE,

	SE_PICKUP,
	SE_ITEM_MENUE,
	SE_EQUIP,
	SE_WALK,
	SE_RUN,
	SE_AVOID,
	SE_PARY,
	SE_PARYED,
	SE_DAMAGE,
	SE_DIE,
	SE_SWORD_DASHATTACK,
	SE_SWORD_ATTACK01,
	SE_SWORD_ATTACK02,
	SE_SWORD_ATTACK03,
	SE_SWORD_ATTACK04,
	SE_SWORD_PARY_ATTACK,
	SE_GREAT_SWORD_DASHATTACK,
	SE_GREAT_SWORD_ATTACK01,
	SE_GREAT_SWORD_ATTACK02,
	SE_GREAT_SWORD_ATTACK03,
	SE_GREAT_SWORD_PARY_ATTACK,
	SE_ULT_PREV_ATTACK,
	SE_ULT_ATTACK,
	SE_ULT_SLASH,
	SE_CHARGE,
	SE_CHARGE_SLASH,

	SE_ENEMY_DIE,
	SE_ENEMY_FIND,
	SE_ALTER_WALK,
	SE_ALTER_RUN,
	SE_ALTER_ATTACK,
	SE_OGRE_WALK,
	SE_OGRE_RUN,
	SE_OGRE_ATTACK01,
	SE_OGRE_ATTACK02,
	SE_WIZARD_WALK,
	SE_WIZARD_RUN,
	SE_WIZARD_ATTACK,
	SE_WIZARD_MAGICBALL,

};

// 読み込むシーン
enum class LoadScene
{
	SYSTEM,		// システム
	TITLE,		// タイトル
	GAME,		// ゲーム
	CLEAR,		// リザルト
	GAMEOVER,		// リザルト
};

// サウンド属性
struct SoundData
{
	std::string path;	// サウンドのパス
};

// サウンドテーブル（名称被りや拡張性の為にクラス化)
class SoundTable
{
public:
	// サウンドテーブルのマップ
	// サウンドID から サウンドパスを取得
	static const std::unordered_map<SoundID, SoundData> Table;
};
