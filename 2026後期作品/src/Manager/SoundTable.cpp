#include "SoundTable.h"

// サウンドID から サウンドパスを取得

// システム用
namespace SoundTable_System
{
	static const std::unordered_map<SoundID, std::string> Table =
	{
		{ SoundID::SE_CARSOL_MOVE, "Data/Music/SE/Carsol.mp3" },
		{ SoundID::SE_BUTTON_PUSH, "Data/Music/SE/PushBtn.mp3" },
		{ SoundID::SE_CANCEL, "Data/Music/SE/Cancel.mp3" },
		{ SoundID::SE_WINDOW, "Data/Music/SE/Window.mp3" },
	};
}

// タイトル画面用
namespace SoundTable_Title
{
	static const std::unordered_map<SoundID, std::string> Table =
	{
		{ SoundID::BGM_TITLE, "Data/Music/BGM/Title.mp3" },
	};
}

// ゲーム画面用
namespace SoundTable_Game
{
	static const std::unordered_map<SoundID, std::string> Table =
	{
		{ SoundID::BGM_BATTLE, "Data/Music/BGM/Battle.mp3" },
		{ SoundID::BGM_GAME, "Data/Music/BGM/Game.mp3" },
		{ SoundID::SE_RUN,	"Data/Music/SE/run.mp3" },
		{ SoundID::SE_PICKUP, "Data/Music/SE/pickup.mp3" },
		{ SoundID::SE_ITEM_MENUE, "Data/Music/SE/hit.mp3" },
		{ SoundID::SE_EQUIP, "Data/Music/SE/hit.mp3" },
		{ SoundID::SE_WALK, "Data/Music/SE/walk.mp3" },
		{ SoundID::SE_AVOID, "Data/Music/SE/wind.mp3" },
		{ SoundID::SE_PARY, "Data/Music/SE/pary.mp3" },
		{ SoundID::SE_PARYED, "Data/Music/SE/friction.mp3" },
		{ SoundID::SE_DAMAGE, "Data/Music/SE/damage.mp3" },
		{ SoundID::SE_DIE, "Data/Music/SE/die.mp3" },
		{ SoundID::SE_SWORD_DASHATTACK, "Data/Music/SE/SwordDash.mp3" },
		{ SoundID::SE_SWORD_ATTACK01, "Data/Music/SE/Sword01.mp3" },
		{ SoundID::SE_SWORD_ATTACK02, "Data/Music/SE/Sword02.mp3" },
		{ SoundID::SE_SWORD_ATTACK03, "Data/Music/SE/Sword03.mp3" },
		{ SoundID::SE_SWORD_ATTACK04, "Data/Music/SE/Sword04.mp3" },
		{ SoundID::SE_SWORD_PARY_ATTACK, "Data/Music/SE/SwordParyAt.mp3" },
		{ SoundID::SE_GREAT_SWORD_DASHATTACK, "Data/Music/SE/GreatSwordDash.mp3" },
		{ SoundID::SE_GREAT_SWORD_ATTACK01, "Data/Music/SE/Sword01.mp3" },
		{ SoundID::SE_GREAT_SWORD_ATTACK02, "Data/Music/SE/GreatSword02.mp3" },
		{ SoundID::SE_GREAT_SWORD_ATTACK03, "Data/Music/SE/GreatSword03.mp3" },
		{ SoundID::SE_GREAT_SWORD_PARY_ATTACK, "Data/Music/SE/GreatSwordParyAt.mp3" },
		{ SoundID::SE_ULT_PREV_ATTACK, "Data/Music/SE/ultPrevAt.mp3" },
		{ SoundID::SE_ULT_ATTACK, "Data/Music/SE/ultAttack.mp3" },
		{ SoundID::SE_ULT_SLASH, "Data/Music/SE/spark.mp3" },
		{ SoundID::SE_CHARGE, "Data/Music/SE/charge.mp3" },
		{ SoundID::SE_CHARGE_SLASH, "Data/Music/SE/chargeSlash.mp3" },
		{ SoundID::SE_ENEMY_DIE, "Data/Music/SE/die.mp3" },
		{ SoundID::SE_ENEMY_FIND, "Data/Music/SE/hit.mp3" },
		{ SoundID::SE_ALTER_WALK, "Data/Music/SE/walk.mp3" },
		{ SoundID::SE_ALTER_RUN, "Data/Music/SE/run.mp3" },
		{ SoundID::SE_ALTER_ATTACK, "Data/Music/SE/hit.mp3" },
		{ SoundID::SE_OGRE_WALK, "Data/Music/SE/walk.mp3" },
		{ SoundID::SE_OGRE_RUN, "Data/Music/SE/run.mp3" },
		{ SoundID::SE_OGRE_ATTACK01, "Data/Music/SE/hit.mp3" },
		{ SoundID::SE_OGRE_ATTACK02, "Data/Music/SE/hit.mp3" },
		{ SoundID::SE_WIZARD_WALK, "Data/Music/SE/walk.mp3" },
		{ SoundID::SE_WIZARD_RUN, "Data/Music/SE/run.mp3" },
		{ SoundID::SE_WIZARD_ATTACK, "Data/Music/SE/spark.mp3" },
		{ SoundID::SE_WIZARD_MAGICBALL, "Data/Music/SE/hit.mp3" },
	};
}

namespace SoundTable_Clear
{
	static const std::unordered_map<SoundID, std::string> Table =
	{
		{ SoundID::BGM_CLEAR, "Data/Music/BGM/Clear.mp3" },
	};
}

namespace SoundTable_GameOver
{
	static const std::unordered_map<SoundID, std::string> Table =
	{
		{ SoundID::BGM_GAMEOVER, "Data/Music/BGM/GameOver.mp3" },
	};
}