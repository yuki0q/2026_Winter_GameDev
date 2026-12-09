#pragma once
#include <DxLib.h>
#include <unordered_map>
#include <string>
#include <vector>

// パラメータ（PlayerParam.csv）
// 初期値はCSVが読めなかった場合のフォールバック値
struct PlayerParam
{
	int   hp = 100;
	float scale = 1.0f;
	VECTOR startPos = { 0.0f, 300.0f, 0.0f };
	VECTOR localPos = { 100.0f, 0.0f, 100.0f };
	float knockbackPower = 10.0f;
	float knockbackTime = 0.2f;
	float lineTopY = 120.0f;
	float capsuleTopY = 160.0f;
	float capsuleDownY = 25.0f;
	float capsuleRadius = 25.0f;
	std::string mainWeapon = "SWORD";	// 右手に持つ武器（アニメ・動きの種類を決める）
	std::string subWeapon = "SHIELD";	// 左手に持つ武器（無ければ NONE）
	std::string rootBone = "mixamorig:Hips";	// ルートモーションで使うルートボーン（モデルのフレーム名または番号）
};

// メイン武器の種類ごとに変わる動きのパラメータ（PlayerStyle.csv）
struct PlayerStyle
{
	float walkSpeed = 5.0f;
	float dashSpeed = 15.0f;
	float attackMove = 4.0f;		// 攻撃中の前進量
	float parryAttackMove = 4.0f;	// パリィ攻撃中の前進量
	float parryedBackSpeed = 20.0f;	// パリィ後の後退初速
	int   comboMax = 4;				// コンボ段数
	float comboGraceTime = 3.0f;	// 攻撃が途切れてからコンボが続けられる猶予時間（秒）
};

// 武器1本ごとのパラメータ（WeaponParam.csv）
struct WeaponParam
{
	std::string slot = "RIGHT_HAND";	// RIGHT_HAND / LEFT_HAND / BACK
	int   attachFrame = -1;				// 取り付けるキャラモデルのフレーム番号
	float scale = 1.0f;
	VECTOR localPos = { 0.0f, 0.0f, 0.0f };
	VECTOR localRot = { 0.0f, 0.0f, 0.0f };	// ラジアン（CSVでは度で指定）
	float colTopY = 0.0f;				// 攻撃判定カプセルの上端（武器ローカルY）
	float colDownY = 0.0f;				// 攻撃判定カプセルの下端（武器ローカルY）
	float colRadius = 0.0f;
	int   damage = 10;
};

// 斬撃（飛び道具）のパラメータ（PlayerSlash.csv）
struct PlayerSlashParam
{
	int   damage = 15;				// 1回あたりのダメージ（敵ごとに1回だけ当たる）
	float speed = 1500.0f;			// 飛ぶ速さ（1秒あたりの距離）
	float range = 1500.0f;			// 飛距離（ここまで飛ぶと消える）
	float width = 120.0f;			// 横幅の半分（当たり判定・見た目の左右の広がり）
	float radius = 30.0f;			// 当たり判定の太さ
	float cooldown = 1.0f;			// 次に撃てるまでの時間（秒）
	float spawnHeight = 90.0f;		// 発射位置の高さ（プレイヤーの足元から）
	float spawnOffset = 80.0f;		// 発射位置の前方へのずれ
};

// 攻撃判定が出ている区間1件分（player_hit.csv）
struct PlayerHitData
{
	float startFrame = 0.0f;	// 判定が出始めるアニメーションのフレーム（この値を含む）
	float endFrame = 0.0f;		// 判定が終わるアニメーションのフレーム（この値は含まない）
	bool isBone = false;		// false: 武器の判定  true: 体の部位（蹴りなど）の判定
	std::string boneStart;		// 体の部位の判定：カプセルの片端になるモデルのフレーム（番号またはフレーム名）
	std::string boneEnd;		// 体の部位の判定：もう片端（省略すると boneStart だけの球）
	float radius = 30.0f;		// 体の部位の判定の半径
	int damage = 10;			// 体の部位の判定の基本ダメージ（武器の判定は、武器のダメージを使う）
};

// アニメーション1件分（PlayerAnim.csv）
struct PlayerAnimData
{
	std::string name;	// 「IDLE」などの名前（enumとの対応はキャラクター側で行う）
	float speed = 30.0f;
	std::string path;	// PATH_MODEL からの相対パス
	std::string rootMotion;	// ルートモーション（NONE / XZ / XYZ。省略すると NONE）
};

class PlayerDataTable
{
public:

	// 全CSVを読み込み直す（デバッグ中の再読み込みにも使用）
	static void Load(void);

	// プレイヤー共通パラメータ
	static const PlayerParam& GetParam(void);
	// 武器種別ごとの動きのパラメータ（weapon は "SWORD" など）
	static const PlayerStyle& GetStyle(const std::string& weapon);
	// 武器1本ごとのパラメータ
	static const WeaponParam& GetWeaponParam(const std::string& weapon);
	// 斬撃（飛び道具）のパラメータ
	static const PlayerSlashParam& GetSlashParam(void);

	// 攻撃モーションごとのダメージ倍率（player_attack.csv）
	// motion は「ATTACK_1」「DASH_ATTACK」「PARRY_ATTACK」など。無ければ 1.0
	static float GetAttackRate(const std::string& weapon, const std::string& motion);
	// 攻撃判定が出ている区間の一覧（player_hit.csv）
	// 武器専用の行を探し、無ければ COMMON の行を返す。
	// 行が無いモーションは空を返す（従来どおり、攻撃中ずっと判定が出る）
	static const std::vector<PlayerHitData>& GetHitWindows(const std::string& weapon,
		const std::string& motion);

	// その武器で使えるアニメーション（共通を含む）に、指定の名前があるか
	static bool HasAnim(const std::string& weapon, const std::string& animName);
	// 武器種別ごとのアニメーション一覧
	// COMMON（共通）に武器専用の行を重ね、同じ名前は武器専用が優先される
	static std::vector<PlayerAnimData> GetAnims(const std::string& weapon);
	// player_anim.csv に行がある武器名の一覧（COMMON を除く）。持ち替えで使うアニメを先に登録するのに使う
	static std::vector<std::string> GetAnimWeaponNames(void);

private:

	static void EnsureLoaded(void);
	static void LoadParam(void);
	static void LoadStyle(void);
	static void LoadWeapon(void);
	static void LoadAnim(void);
	static void LoadAttack(void);
	static void LoadSlash(void);
	static void LoadHit(void);

	static inline bool isLoaded_ = false;
	static inline PlayerParam param_;
	static inline PlayerSlashParam slash_;
	static inline PlayerStyle defaultStyle_{};
	static inline WeaponParam defaultWeaponParam_{};
	static inline std::vector<PlayerHitData> emptyHitWindows_{};
	static inline std::unordered_map<std::string, PlayerStyle> styles_;
	static inline std::unordered_map<std::string, WeaponParam> weapons_;
	static inline std::unordered_map<std::string, std::vector<PlayerAnimData>> anims_;
	static inline std::unordered_map<std::string, std::unordered_map<std::string, float>> attackRates_;
	static inline std::unordered_map<std::string, std::vector<PlayerHitData>> hits_;
};