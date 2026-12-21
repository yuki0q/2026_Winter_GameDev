#include "Player.h"
#include "../../../Manager/ResourceManager.h"
#include "../../../Manager/Resource.h"
#include "../../../Utility/AsoUtility.h"
#include "../../../Manager/InputManager.h"
#include "../../../Manager/SceneManager.h"
#include "../../../Manager/SoundManager.h"
#include "../../../Manager/Camera.h"
#include "../../../Application.h"
#include "../../Collider/ColliderLine.h"
#include "../../Collider/ColliderCapsule.h"
#include "../Weapon/WeaponManager.h"
#include "../Weapon/WeaponSword.h"
#include "../Weapon/WeaponGreatSword.h"
#include "../Weapon/WeaponShield.h"
#include "../../../Effect/EffekseerEffect.h"
#include <Windows.h>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <unordered_map>
#include <vector>
#include <string>
#include <cmath>

namespace
{
	// 武器種別から装備するモデルのリソースを決める
	// 武器を増やす時は ResourceManager::SRC にモデルを登録して、ここに case を足す
	bool GetWeaponModelSrc(WEAPON_TYPE type, ResourceManager::SRC& outSrc)
	{
		switch (type)
		{
		case WEAPON_TYPE::SWORD:
			outSrc = ResourceManager::SRC::MDL_SWORD;
			return true;
		case WEAPON_TYPE::SHIELD:
			outSrc = ResourceManager::SRC::MDL_SHIELD;
			return true;
		case WEAPON_TYPE::GREAT_SWORD:
			outSrc = ResourceManager::SRC::MDL_GREAT_SWORD;
			return true;
		default:
			return false;
		}
	}

	// 武器種別から武器クラスを生成
	std::shared_ptr<WeaponBase> CreateWeapon(WEAPON_TYPE type)
	{
		switch (type)
		{
		case WEAPON_TYPE::SWORD:
			return std::make_shared<WeaponSword>();
		case WEAPON_TYPE::SHIELD:
			return std::make_shared<WeaponShield>();
		case WEAPON_TYPE::GREAT_SWORD:
			return std::make_shared<WeaponGreatSword>();
		default:
			return nullptr;
		}
	}

	// player_anim.csv の name 列の文字列から、アニメーションの種類を求める（対応表に無ければ false）
	bool FindAnimType(const std::string& name, Player::ANIM_TYPE& outType)
	{
		static const std::unordered_map<std::string, Player::ANIM_TYPE> TABLE = {
		{ "IDLE",         Player::ANIM_TYPE::IDLE },
		{ "WALK",          Player::ANIM_TYPE::WALK },
		{ "RUN",          Player::ANIM_TYPE::RUN },
		{ "WEAPON_RUN",   Player::ANIM_TYPE::WEAPON_RUN },
		{ "FAST_RUN",      Player::ANIM_TYPE::FAST_RUN },
		{ "JUMP",          Player::ANIM_TYPE::JUMP },
		{ "ATTACK_1",      Player::ANIM_TYPE::ATTACK_1 },
		{ "ATTACK_2",      Player::ANIM_TYPE::ATTACK_2 },
		{ "ATTACK_3",     Player::ANIM_TYPE::ATTACK_3 },
		{ "ATTACK_4",     Player::ANIM_TYPE::ATTACK_4 },
		{ "PREV_CHARGE",     Player::ANIM_TYPE::PREV_CHARGE },
		{ "CHARGING",     Player::ANIM_TYPE::CHARGING },
		{ "CHARGE_ATTACK",     Player::ANIM_TYPE::CHARGE_ATTACK },
		{ "DASH_ATTACK",   Player::ANIM_TYPE::DASH_ATTACK },
		{ "PREV_SLASH_ATTACK",   Player::ANIM_TYPE::PREV_SLASH_ATTACK },
		{ "SLASH_ATTACK",   Player::ANIM_TYPE::SLASH_ATTACK },
		{ "AVOID",         Player::ANIM_TYPE::AVOID },
		{ "PARRY",         Player::ANIM_TYPE::PARRY },
		{ "PARRYED",       Player::ANIM_TYPE::PARRYED },
		{ "PARRY_ATTACK",  Player::ANIM_TYPE::PARRYATTACK },
		{ "SHEATHING",     Player::ANIM_TYPE::SHEATHING },
		{ "UNSHEATHED",    Player::ANIM_TYPE::UNSHEATHED },
		{ "DAMAGE",        Player::ANIM_TYPE::DAMAGE },
		{ "DIE",           Player::ANIM_TYPE::DIE },
		};

		auto it = TABLE.find(name);
		if (it == TABLE.end())
		{
			return false;
		}

		outType = it->second;
		return true;
	}

	// CSV上のスロット名から WEAPON_SLOT へ
	WEAPON_SLOT SlotFromName(const std::string& name)
	{
		if (name == "LEFT_HAND") return WEAPON_SLOT::LEFT_HAND;
		if (name == "BACK")      return WEAPON_SLOT::BACK;
		return WEAPON_SLOT::RIGHT_HAND;
	}

	// player_anim.csv の rootMotion 列（NONE / XZ / XYZ）を数値に変換する（0: なし  1: XZのみ  2: XYZ）
	int ParseRootMotion(const std::string& str)
	{
		std::string upper = str;
		for (auto& c : upper)
		{
			if (c >= 'a' && c <= 'z') { c = static_cast<char>(c - 'a' + 'A'); }
		}

		if (upper == "XZ") { return 1; }
		if (upper == "XYZ") { return 2; }
		return 0;
	}

	// モデルのフレーム（ボーン）の一覧を、出力ウィンドウに表示する（デバッグ用）
	// player_hit.csv の boneStart / boneEnd に、番号またはフレーム名を書く時の確認に使う
	void DumpModelFrames(int modelId)
	{
		const int num = MV1GetFrameNum(modelId);
		for (int i = 0; i < num; i++)
		{
			char text[256];
			std::snprintf(text, sizeof(text), "[Player] frame %d: %s\n", i, MV1GetFrameName(modelId, i));
			OutputDebugStringA(text);
		}
	}

	// 武器モデルの複製を読み込む（モデルが登録されていなければ -1）
	int LoadWeaponModel(WEAPON_TYPE type)
	{
		ResourceManager::SRC src;
		if (!GetWeaponModelSrc(type, src))
		{
			return -1;
		}
		return ResourceManager::GetInstance().LoadModelDuplicate(src);
	}

	const int ULT_MAX = 100;

	// 武器種別とコンボ段数（0: DASH_ATTACK, 1?4: ATTACK_1?4）から攻撃SEを選ぶ
	bool TryGetAttackSoundId(WEAPON_TYPE weaponType, int attackStep, SoundID& outId)
	{
		if (weaponType == WEAPON_TYPE::GREAT_SWORD)
		{
			switch (attackStep)
			{
			case 0: outId = SoundID::SE_GREAT_SWORD_DASHATTACK; return true;
			case 1: outId = SoundID::SE_GREAT_SWORD_ATTACK01;   return true;
			case 2: outId = SoundID::SE_GREAT_SWORD_ATTACK02;   return true;
			case 3: outId = SoundID::SE_GREAT_SWORD_PARY_ATTACK;   return true;
			default: return false;
			}
		}

		// デフォルト（SWORD など）
		switch (attackStep)
		{
		case 0: outId = SoundID::SE_SWORD_DASHATTACK; return true;
		case 1: outId = SoundID::SE_SWORD_ATTACK01;   return true;
		case 2: outId = SoundID::SE_SWORD_ATTACK02;   return true;
		case 3: outId = SoundID::SE_SWORD_ATTACK03;   return true;
		case 4: outId = SoundID::SE_SWORD_ATTACK04;   return true;
		default: return false;
		}
	}

	// 武器種別からパリィ攻撃SEを選ぶ
	bool TryGetParryAttackSoundId(WEAPON_TYPE weaponType, SoundID& outId)
	{
		if (weaponType == WEAPON_TYPE::GREAT_SWORD)
		{
			outId = SoundID::SE_GREAT_SWORD_PARY_ATTACK;
			return true;
		}

		outId = SoundID::SE_SWORD_PARY_ATTACK;
		return true;
	}

	const float CHARGE_STAGE_TIME = 0.45f; // 1段階あたりの必要秒数
	const int CHARGE_MAX_LEVEL = 3;

	bool TryStartGreatSwordCharge(Player& player, WEAPON_TYPE weaponType, bool isParryTrgDown)
	{
		return weaponType == WEAPON_TYPE::GREAT_SWORD && isParryTrgDown;
	}

	float GetChargeDamageMultiplier(int chargeLevel)
	{
		switch (chargeLevel)
		{
		case 1:  return 2.0f;
		case 2:  return 2.5f;
		case 3:  return 3.5f;
		default: return 1.0f;
		}
	}
}

Player::Player(void)
	:
	mainWeaponType_(WEAPON_TYPE::NONE),
	subWeaponType_(WEAPON_TYPE::NONE),
	mainHandle_(-1),
	subHandle_(-1),
	isParry_(false),
	currentState_(),
	isDashEnable_(true),
	attackStep_(),
	parryedBackSpeed_(),
	hasComboInput_(false),
	comboTimer_(0.0f),
	lastAttackStep_(0),
	isWarning_(false),
	isSlash_(false),
	ultGage_(0),
	maxUltGage_(ULT_MAX),
	slashCooldown_()
{
	// CSVからパラメータを取得（Init()より前に確定させる）
	param_ = PlayerDataTable::GetParam();
	mainWeaponType_ = NameToWeaponType(param_.mainWeapon);
	subWeaponType_ = NameToWeaponType(param_.subWeapon);

	// メイン武器の種類に応じた動きのパラメータ
	style_ = PlayerDataTable::GetStyle(param_.mainWeapon);
}

Player::~Player(void)
{
}

void Player::Draw(void)
{
	if (isDead_) return;

	CharactorBase::Draw();

	weaponManager_->Draw();

	// 体の部位（蹴りなど）の攻撃判定の表示（1キーのデバッグ表示）
	if (isDebug_ && bodyAttackEnable_ && bodyHitCollider_)
	{
		bodyHitCollider_->Draw();
	}

	if (!isDebug_)return;
	DrawDegug();
}

void Player::Release(void)
{
	CharactorBase::Release();
	weaponManager_->Release();

	if (auto* sound = SoundManager::GetInstance())
	{
		sound->DeleteSEHandle(walkSeHandle_);
		sound->DeleteSEHandle(runSeHandle_);
	}

	if (mainHandle_ != -1) { MV1DeleteModel(mainHandle_); }
	if (subHandle_ != -1) { MV1DeleteModel(subHandle_); }
}

void Player::OnDamage(int damage ,VECTOR attackedPos)
{
	if (hp_ <= 0 || (currentState_ == STATE::DAMAGE) || (currentState_ == STATE::PARRYATTACK)
		|| (currentState_ == STATE::AVOID) || (currentState_ == STATE::PREV_ULT_ATTACK)
		|| (currentState_ == STATE::ULT_ATTACK)) return;

	hp_ -= damage;

	if (hp_ <= 0)
	{
		hp_ = 0;
		ChangeState(STATE::DIE);
	}
	else
	{
		// ダメージを受けたときにDAMAGEステートに移行する
		ChangeState(STATE::DAMAGE);

		KnockBack(attackedPos, param_.knockbackPower, param_.knockbackTime);
	}
}

void Player::InDamage(int damage)
{
	if (hp_ <= 0 || (currentState_ == STATE::DAMAGE) || (currentState_ == STATE::PARRYATTACK)
		|| (currentState_ == STATE::AVOID)) return;

	hp_ -= damage;

	if (hp_ <= 0)
	{
		hp_ = 0;
		ChangeState(STATE::DIE);
	}
	else
	{
		// ダメージを受けたときにDAMAGEステートに移行する
		ChangeState(STATE::DAMAGE);
	}
}

void Player::AddHP(int addDamage)
{
	if (hp_ <= 0)return;
	hp_ += addDamage;

	if (hp_ >= hpMax_)
	{
		hp_ = hpMax_;
		ChangeState(STATE::IDLE);
	}
}

void Player::SetPosition(const VECTOR& pos)
{
	transform_.pos = pos;
	transform_.Update();
}

void Player::ClearParry(void)
{
	isParry_ = true;
}

void Player::LookAt(const VECTOR& targetPos)
{
	VECTOR dir = VSub(targetPos, transform_.pos);
	dir.y = 0.0f; // Y軸方向の傾きを無視して水平方向のみにする

	if (VSize(dir) > 0.001f)
	{
		dir = AsoUtility::VNormalize(dir);

		// 方向ベクトルからクォータニオンの回転を作成して反映
		float angle = atan2f(dir.x, dir.z);
		transform_.quaRot = Quaternion::AngleAxis(angle, AsoUtility::AXIS_Y);
		transform_.Update();
	}
}

void Player::InitLoad(void)
{
	transform_.SetModel(resMng_.LoadModelDuplicate(
		ResourceManager::SRC::MDL_PLAYER));
	
	weaponManager_ = std::make_shared<WeaponManager>();

	// 武器モデル（種類は player_param.csv の mainWeapon / subWeapon）
	mainHandle_ = LoadWeaponModel(mainWeaponType_);
	subHandle_ = LoadWeaponModel(subWeaponType_);
}

void Player::UpdateProcess(void)
{
	if (isDead_) return;

	if (isEventLocked_)
	{
		movePow_ = AsoUtility::VECTOR_ZERO;
		moveSpeed_ = 0.0f;
		return;
	}

	// コンボ猶予時間の経過
	UpdateComboTimer();

	// 斬撃（飛び道具）の発射
	UpdateSlash();

	movePow_ = AsoUtility::VECTOR_ZERO;
	moveSpeed_ = 0.0f;

	// 現在のステートに応じた更新処理を実行
	switch (currentState_)
	{
	case STATE::IDLE:   
		UpdateIdle();   
		break;
	case STATE::WALK:   
		UpdateWalk();   
		break;
	case STATE::RUN:    
		UpdateRun();    
		break;
	case STATE::AVOID:
		UpdateAvoid();    
		break;
	case STATE::ATTACK: 
		UpdateAttack();
		break;
	case STATE::CHARGE:
		UpdateCharge();
		break;
	case STATE::CHARGE_ATTACK:
		UpdateChargeAttack();
		break;
	case STATE::PARRY: 
		UpdateParry();  
		break;
	case STATE::PARRYED: 
		UpdateParryed();  
		break;
	case STATE::PARRYATTACK:
		UpdateParryAttack();
		break;
	case STATE::PREV_ULT_ATTACK:
		UpdatePrevUltAttack();
		break;
	case STATE::ULT_ATTACK:
		UpdateUltAttack();
		break;
	case STATE::DAMAGE: 
		UpdateDamage();  
		break;
	case STATE::DIE: 
		UpdateDie();  
		break;
	case STATE::END: 
		UpdateEnd();  
		break;
	}
}

float Player::GetAttackDamageRate(void) const
{
	if (currentState_ == STATE::CHARGE_ATTACK)
	{
		return GetChargeDamageMultiplier(chargeLevel_);
	}
	// 現在のモーション名（player_anim.csv の name と同じ名前で player_attack.csv を引く）
	const std::string motion = GetCurrentMotionName();

	// 攻撃中以外は等倍
	if (motion.empty())
	{
		return 1.0f;
	}

	return PlayerDataTable::GetAttackRate(param_.mainWeapon, motion);
}

int Player::CalcAttackDamage(int baseDamage) const
{
	int damage = static_cast<int>(std::lround(
		static_cast<float>(baseDamage) * GetAttackDamageRate()));

	// 倍率を小さくしすぎても、ヒットした攻撃のダメージが0にならないようにする
	return damage < 1 ? 1 : damage;
}

void Player::AddUltGage(int ultGage)
{
	if (ultGage_ >= ULT_MAX) return;
	ultGage_ += ultGage;

	if (ultGage_ > 100) ultGage_ = 100;
}


void Player::CreateSlash(void)
{
	if (!isSlash_)return;

	const PlayerSlashParam slash = PlayerDataTable::GetSlashParam();

	// プレイヤーの向いている方向（水平）に、少し前・少し高い位置から発射
	VECTOR dir = transform_.GetForward();
	dir.y = 0.0f;
	if (VSize(dir) < 0.001f)
	{
		dir = AsoUtility::DIR_F;
	}
	dir = AsoUtility::VNormalize(dir);

	VECTOR pos = VAdd(transform_.pos, VScale(dir, slash.spawnOffset));
	pos.y += slash.spawnHeight;

	if (onFireSlash_)
	{
		onFireSlash_(pos, dir);
	}

	isSlash_ = false;
	ultGage_ -= ULT_MAX;
}

void Player::UpdateSlash(void)
{
	// 斬撃を撃つキー
	auto const& ins = InputManager::GetInstance();
	bool IsUlt = ins.IsActionTrgDown(InputManager::ACTION::ULTIMET);

	// クールタイムの経過
	if (slashCooldown_ > 0.0f)
	{
		slashCooldown_ -= scnMng_.GetDeltaTime();
	}

	// 撃てるのは、待機・歩き・走りの間だけ（攻撃・回避・パリィ・被ダメージ中は撃てない）
	if (currentState_ != STATE::IDLE &&
		currentState_ != STATE::WALK &&
		currentState_ != STATE::ATTACK &&
		currentState_ != STATE::RUN)
	{
		return;
	}

	if (slashCooldown_ > 0.0f || !onFireSlash_) return;

	if (!IsUlt) return;

	const PlayerSlashParam slash = PlayerDataTable::GetSlashParam();
	slashCooldown_ = slash.cooldown;
}

void Player::UpdateRootMotion(void)
{
	// 今のアニメーションのルートモーション設定
	auto it = animRootMotion_.find(currentAnimId_);
	const int mode = (it != animRootMotion_.end()) ? it->second : 0;

	// ルートモーションを使わないアニメーションでは何もしない
	if (mode == 0)
	{
		rootMotionSerial_ = -1;
		return;
	}

	const int rootFrame = ResolveModelFrame(param_.rootBone);
	if (rootFrame < 0)
	{
		return;
	}

	// Transform::Update で設定済みの、モデルの行列（移動・回転・拡大だけ。アニメーションは含まない）
	const MATRIX modelMat = MV1GetMatrix(transform_.modelId);

	// ルートボーンの現在位置を、モデル空間（キャラクターの座標や向きを除いた空間）で求める
	// （アニメーション適用後の位置なので、アニメーションがルートボーンを動かした分が含まれる）
	const VECTOR rootNow = VTransform(
		MV1GetFramePosition(transform_.modelId, rootFrame), MInverse(modelMat));

	// アニメーションを再生し始めた最初のフレームは、基準の位置を記録するだけ
	if (rootMotionSerial_ != animPlaySerial_)
	{
		rootMotionSerial_ = animPlaySerial_;
		rootRef_ = rootNow;
		rootPrev_ = rootNow;
		return;
	}

	// 前フレームからの移動量と、再生開始からの移動量（どちらもモデル空間）
	VECTOR delta = VSub(rootNow, rootPrev_);
	VECTOR offset = VSub(rootNow, rootRef_);
	rootPrev_ = rootNow;

	// XZ だけの場合は、上下の動きは座標に反映せず、アニメーションの見た目のままにする
	if (mode == 1)
	{
		delta.y = 0.0f;
		offset.y = 0.0f;
	}

	const bool blockRootMove = CheckEnemyCapsuleOverlap();
	if (!blockRootMove)
	{
		// キャラクターの座標を、ルートボーンが動いた分だけ移動する
		//    （モデルの向き・拡大を反映したワールドでの移動量にする）
		transform_.pos = VAdd(transform_.pos, VTransformSR(delta, modelMat));
		transform_.Update();
	}

	// 見た目のモデルは、ルートボーンが動いた分だけ元へ戻す
	//    （そのままだと、アニメーションの移動と座標の移動が二重にかかってしまう）
	MV1SetMatrix(transform_.modelId,
		MMult(MGetTranslate(VScale(offset, -1.0f)), MV1GetMatrix(transform_.modelId)));

}

std::string Player::GetCurrentMotionName(void) const
{
	switch (currentState_)
	{
	case STATE::ATTACK:
		// ダッシュ攻撃(0段) と、コンボ段(1～)
		return attackStep_ == 0 ? std::string("DASH_ATTACK")
			: "ATTACK_" + std::to_string(attackStep_);
		/*if (attackStep_ == 0)
		{
			static const std::string kDashAttack = "DASH_ATTACK";
			return kDashAttack;
		}
		return "ATTACK_" + std::to_string(attackStep_);*/

	case STATE::PARRYATTACK:
		return "PARRY_ATTACK";
	/*{
		static const std::string kParryAttack = "PARRY_ATTACK";
		return kParryAttack;
	}*/

	default:
		// 攻撃中ではない
		return "";
	}
}

void Player::UpdateHitWindow(void)
{
	const std::string motion = GetCurrentMotionName();

	// 攻撃中のモーションでなければ、体の部位の判定は出さない
	// （武器の判定は、従来どおり各状態の更新が切り替える）
	if (motion.empty())
	{
		bodyAttackEnable_ = false;
		hitMotion_.clear();
		hitWindowsPtr_ = nullptr;
		return;
	}

	// モーションが変わったら、そのモーションの判定の区間（player_hit.csv）を取得し直す
	if (motion != hitMotion_)
	{
		hitMotion_ = motion;
		hitWindowsPtr_ = &PlayerDataTable::GetHitWindows(param_.mainWeapon, motion);
		bodyHitWindow_ = -1;
	}

	// 行が無いモーションは、従来どおり（攻撃中ずっと、状態の更新が決めた通りに判定が出る）
	if (hitWindowsPtr_ == nullptr || hitWindowsPtr_->empty())
	{
		bodyAttackEnable_ = false;
		return;
	}

	// 今のフレームが、どの区間に入っているか（複数あれば最初に見つかったもの）
	int active = -1;
	for (int i = 0; i < static_cast<int>(hitWindowsPtr_->size()); i++)
	{
		const PlayerHitData& w = (*hitWindowsPtr_)[i];
		if (motionFrame_ >= w.startFrame && motionFrame_ < w.endFrame)
		{
			active = i;
			break;
		}
	}

	// 武器の判定は、区間の間だけ出す（区間の外では、状態の更新が出していても切る）
	const bool isWeaponHit = (active >= 0 && !(*hitWindowsPtr_)[active].isBone);
	weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, isWeaponHit);

	// 体の部位の判定は、区間の間だけ、ボーンの位置へ合わせて出す
	if (active >= 0 && (*hitWindowsPtr_)[active].isBone)
	{
		UpdateBodyCollider((*hitWindowsPtr_)[active], active);
	}
	else
	{
		bodyAttackEnable_ = false;
	}
}

void Player::UpdateBodyCollider(const PlayerHitData& hit, int windowIndex)
{
	const int frameA = ResolveModelFrame(hit.boneStart);
	const int frameB = hit.boneEnd.empty() ? frameA : ResolveModelFrame(hit.boneEnd);

	// フレームが見つからない場合は、判定を出さない
	if (frameA < 0 || frameB < 0)
	{
		bodyAttackEnable_ = false;
		return;
	}

	// 区間が変わった時（または未作成）に、半径に合わせてコライダを作り直す
	if (!bodyHitCollider_ || bodyHitWindow_ != windowIndex)
	{
		bodyHitTransform_.pos = AsoUtility::VECTOR_ZERO;
		bodyHitTransform_.quaRot = Quaternion::Identity();
		bodyHitTransform_.scl = AsoUtility::VECTOR_ONE;
		bodyHitTransform_.Update();

		bodyHitCollider_ = std::make_unique<ColliderCapsule>(
			ColliderBase::TAG::WEAPON, &bodyHitTransform_,
			AsoUtility::VECTOR_ZERO, AsoUtility::VECTOR_ZERO, hit.radius);

		bodyHitWindow_ = windowIndex;
	}

	// ボーンの現在のワールド座標（アニメーションの更新後なので、今のポーズの位置）
	VECTOR start = MV1GetFramePosition(transform_.modelId, frameA);
	VECTOR end = MV1GetFramePosition(transform_.modelId, frameB);

	// 片端だけの指定（球）の場合は、長さ0のカプセルにならないように少しだけずらす
	if (frameA == frameB)
	{
		end.y -= 1.0f;
	}

	// Transform は原点に置いて、カプセルの両端をワールド座標で直接指定する
	// （敵の攻撃用コライダと同じ方法）
	bodyHitTransform_.pos = AsoUtility::VECTOR_ZERO;
	bodyHitTransform_.quaRot = Quaternion::Identity();
	bodyHitTransform_.scl = AsoUtility::VECTOR_ONE;
	bodyHitTransform_.Update();

	bodyHitCollider_->SetLocalPosTop(start);
	bodyHitCollider_->SetLocalPosDown(end);

	bodyAttackEnable_ = true;
	bodyBaseDamage_ = hit.damage;

}

int Player::ResolveModelFrame(const std::string& name)
{
	if (name.empty())
	{
		return -1;
	}

	auto it = frameCache_.find(name);
	if (it != frameCache_.end())
	{
		return it->second;
	}

	// 数字だけなら、フレーム番号として扱う。そうでなければ、フレーム名として探す
	bool isNumber = true;
	for (char c : name)
	{
		if (!std::isdigit(static_cast<unsigned char>(c)))
		{
			isNumber = false;
			break;
		}
	}

	int index = isNumber ? std::atoi(name.c_str()) : MV1SearchFrame(transform_.modelId, name.c_str());

	// 存在しない番号・名前は、1回だけ出力ウィンドウに知らせる
	if (index < 0 || index >= MV1GetFrameNum(transform_.modelId))
	{
		OutputDebugStringA(("[Player] player_hit.csv のフレームが見つかりません: " + name + "\n").c_str());
		index = -1;
	}

	frameCache_[name] = index;
	return index;

}

const ColliderBase* Player::GetActiveAttackCollider(void) const
{
	// 体の部位（蹴りなど）の判定が出ていれば、それを優先
	if (bodyAttackEnable_ && bodyHitCollider_)
	{
		return bodyHitCollider_.get();
	}

	// 武器の判定
	const auto& weapon = weaponManager_->GetWeapon(WEAPON_SLOT::RIGHT_HAND);
	if (weapon && weapon->IsAttackEnable())
	{
		return weapon->GetCollider();
	}

	return nullptr;

}

int Player::GetAttackBaseDamage(void) const
{
	if (bodyAttackEnable_)
	{
		return bodyBaseDamage_;
	}

	const auto& weapon = weaponManager_->GetWeapon(WEAPON_SLOT::RIGHT_HAND);
	return weapon ? weapon->GetDamage() : 0;

}

std::string Player::GetMotionDebugText(void) const
{
	const std::string motion = GetCurrentMotionName();
	if (motion.empty())
	{
		return "";
	}

	char text[160];
	std::snprintf(text, sizeof(text), "%s  frame: %.1f  hit: %s",
		motion.c_str(), motionFrame_, GetActiveAttackCollider() ? "ON" : "off");
	return text;

}

void Player::UpdateComboTimer(void)
{
	if (comboTimer_ <= 0.0f)
	{
		return;
	}

	comboTimer_ -= scnMng_.GetDeltaTime();

	// 猶予切れでコンボのカウントをリセット
	if (comboTimer_ <= 0.0f)
	{
		ResetCombo();
	}
}

int Player::GetStartAttackStep(void) const
{
	// 猶予中で、まだ続きの段がある場合は、前回の次の段から再開
	if (comboTimer_ > 0.0f &&
		lastAttackStep_ >= 1 && lastAttackStep_ < style_.comboMax)
	{
		return lastAttackStep_ + 1;
	}

	return 1;
}

void Player::ResetCombo(void)
{
	comboTimer_ = 0.0f;
	lastAttackStep_ = 0;
}

bool Player::CheckEnemyCapsuleOverlap(void) const
{
	if (isCapsuleOverlapping_)
	{
		return true;
	}

	const int capsuleType = static_cast<int>(COLLIDER_TYPE::CAPSULE);
	auto it = ownColliders_.find(capsuleType);
	if (it == ownColliders_.end() || it->second == nullptr)
	{
		return false;
	}

	const auto* selfCapsule = dynamic_cast<const ColliderCapsule*>(it->second);
	if (selfCapsule == nullptr)
	{
		return false;
	}

	for (const auto* hitCol : hitColliders_)
	{
		if (hitCol == nullptr || hitCol->GetTag() != ColliderBase::TAG::ENEMY)
		{
			continue;
		}

		const auto* enemyCapsule = dynamic_cast<const ColliderCapsule*>(hitCol);
		if (enemyCapsule != nullptr && selfCapsule->IsHit(enemyCapsule))
		{
			return true;
		}
	}

	return false;
}

void Player::ChangeState(STATE state)
{
	// 必殺技前のカメラ演出を終える（PREV_ULT_ATTACK から別のステートへ移る時。通常は ULT_ATTACK への移行）
	// 被ダメージや死亡で中断された場合も、ここで確実にカメラを元の向きへ戻す
	if (currentState_ == STATE::PREV_ULT_ATTACK && state != STATE::PREV_ULT_ATTACK)
	{
		Camera* camera = scnMng_.GetCamera();
		if (camera)
		{
			camera->EndFrontView();
		}
	}

	if (currentState_ == STATE::CHARGE && state != STATE::CHARGE)
	{
		if (auto* eff = EffekseerEffect::GetInstance())
		{
			eff->ChargeEffectStop();
		}
	}

	currentState_ = state;

	switch (currentState_)
	{
	case STATE::IDLE:
		PlayAnim(ANIM_TYPE::IDLE, true);
		moveDir_ = Quaternion::PosAxis(transform_.quaRot, AsoUtility::DIR_F);
		break;
	case STATE::WALK:
		PlayAnim(ANIM_TYPE::WALK, true);
		break;
	case STATE::RUN:
		PlayAnim(ANIM_TYPE::WEAPON_RUN, true);
		break;
	case STATE::AVOID:
		PlayAnim(ANIM_TYPE::AVOID, false);
		SoundManager::GetInstance()->PlaySE(SoundID::SE_AVOID);
		break;
	case STATE::ATTACK:
		// 猶予からの再開でも新規でも、攻撃中は猶予を使わない（終了時に改めて設定する）
		comboTimer_ = 0.0f;
		// 攻撃開始時にダッシュ入力をリセット
		isDashEnable_ = false; 
		// 先行入力フラグをクリア
		hasComboInput_ = false; 

		// 攻撃ステップに応じたアニメーションの再生
		if (attackStep_ == 0)
		{
			PlayAnim(ANIM_TYPE::DASH_ATTACK, false);
		}
		if (attackStep_ == 1)
		{
			PlayAnim(ANIM_TYPE::ATTACK_1, false);
		}
		else if (attackStep_ == 2)
		{
			PlayAnim(ANIM_TYPE::ATTACK_2, false);
		}
		else if (attackStep_ == 3)
		{
			PlayAnim(ANIM_TYPE::ATTACK_3, false);
		}
		else if (attackStep_ == 4)
		{
			PlayAnim(ANIM_TYPE::ATTACK_4, false);
		}

		// 装備中のメイン武器に応じた攻撃SEを再生
		if (auto* sound = SoundManager::GetInstance())
		{
			SoundID seId;
			if (TryGetAttackSoundId(mainWeaponType_, attackStep_, seId))
			{
				sound->PlaySE(seId);
			}
		}
		
		break;
	case STATE::CHARGE:
		chargeTime_ = 0.0f;
		chargeLevel_ = 0;
		isDashEnable_ = false;
		hasComboInput_ = false;
		ResetCombo();
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, false);
		// 溜め中モーション（csvに専用アニメがあればそちらに変更）
		PlayAnim(ANIM_TYPE::PREV_CHARGE, false);
		//SoundManager::GetInstance()->PlaySE(SoundID::SE_CHARGE);
		break;

	case STATE::CHARGE_ATTACK:
		isDashEnable_ = false;
		hasComboInput_ = false;
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, true);
		
		PlayAnim(ANIM_TYPE::CHARGE_ATTACK, false);
		SoundManager::GetInstance()->PlaySE(SoundID::SE_CHARGE_SLASH);
		
		break;
	case STATE::PARRY:
		PlayAnim(ANIM_TYPE::PARRY, false);
		isDashEnable_ = false;
		{
			Camera* camera = scnMng_.GetCamera();
			if (camera)
			{
				// プレイヤーの現在地から少し前方の座標をズーム中心にする
				VECTOR forward = Quaternion::PosAxis(transform_.quaRot, AsoUtility::DIR_F);
				VECTOR zoomPoint1 = transform_.pos;
				VECTOR zoomPoint2 = VAdd(transform_.pos, VScale(forward, 150.0f)); // 前方150の地点

				// 演出時間（例: 1.5秒間ズーム）
				camera->TriggerZoomIn(zoomPoint1, zoomPoint2, 1.0f);
			}
		}
		break;
	case STATE::PARRYED:
		PlayAnim(ANIM_TYPE::PARRYED, false);
		SoundManager::GetInstance()->PlaySE(SoundID::SE_PARYED);
		parryedBackSpeed_ = style_.parryedBackSpeed;
		moveDir_ = Quaternion::PosAxis(transform_.quaRot, AsoUtility::DIR_F);
		isDashEnable_ = false;
		break;
	case STATE::PARRYATTACK:
		PlayAnim(ANIM_TYPE::PARRYATTACK, false);
		isDashEnable_ = false;

		if (auto* sound = SoundManager::GetInstance())
		{
			SoundID seId;
			if (TryGetParryAttackSoundId(mainWeaponType_, seId))
			{
				sound->PlaySE(seId);
			}
		}

		break;
	case STATE::PREV_ULT_ATTACK:
		PlayAnim(ANIM_TYPE::PREV_SLASH_ATTACK, false);
		SoundManager::GetInstance()->PlaySE(SoundID::SE_ULT_PREV_ATTACK);
		isDashEnable_ = false;
		isSlash_ = false;
		{
			Camera* camera = scnMng_.GetCamera();
			if (camera)
			{
				// プレイヤーの現在地から少し前方の座標をズーム中心にする
				VECTOR forward = Quaternion::PosAxis(transform_.quaRot, AsoUtility::DIR_F);
				VECTOR zoomPoint1 = transform_.pos;
				VECTOR zoomPoint2 = VAdd(transform_.pos, VScale(forward, 150.0f)); // 前方150の地点

				// 演出時間（例: 1.5秒間ズーム）
				//camera->TriggerZoomIn(zoomPoint1, zoomPoint2, 1.0f);

				camera->StartEventShot(Camera::EVENT_SHOT::FRONT);
			}
		}
		break;
	case STATE::ULT_ATTACK:
		PlayAnim(ANIM_TYPE::SLASH_ATTACK, false);
		SoundManager::GetInstance()->PlaySE(SoundID::SE_ULT_ATTACK);
		isDashEnable_ = false;
		isSlash_ = true;
		break;
	case STATE::DAMAGE:
		PlayAnim(ANIM_TYPE::DAMAGE, false);
		SoundManager::GetInstance()->PlaySE(SoundID::SE_DAMAGE);
		// 攻撃終了時は判定をオフにする
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, false);
		isDashEnable_ = false;
		break;
	case STATE::DIE:
		PlayAnim(ANIM_TYPE::DIE, false);
		SoundManager::GetInstance()->PlaySE(SoundID::SE_DIE);
		// 攻撃終了時は判定をオフにする
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, false);
		break;
	case STATE::END:
		break;
	}

	isParry_ = false;
}

VECTOR Player::GetInputDirection(bool& IsDash)
{
	auto& ins = InputManager::GetInstance();
	VECTOR dir = AsoUtility::VECTOR_ZERO;
	IsDash = false;

	if (ins.IsNew(KEY_INPUT_W)) { dir = AsoUtility::DIR_F; }
	if (ins.IsNew(KEY_INPUT_A)) { dir = AsoUtility::DIR_L; }
	if (ins.IsNew(KEY_INPUT_S)) { dir = AsoUtility::DIR_B; }
	if (ins.IsNew(KEY_INPUT_D)) { dir = AsoUtility::DIR_R; }

	if (ins.IsNew(KEY_INPUT_W) && ins.IsNew(KEY_INPUT_A)) { dir = AsoUtility::DIR_FL; }
	if (ins.IsNew(KEY_INPUT_W) && ins.IsNew(KEY_INPUT_D)) { dir = AsoUtility::DIR_FR; }
	if (ins.IsNew(KEY_INPUT_S) && ins.IsNew(KEY_INPUT_A)) { dir = AsoUtility::DIR_BL; }
	if (ins.IsNew(KEY_INPUT_S) && ins.IsNew(KEY_INPUT_D)) { dir = AsoUtility::DIR_BR; }

	if (ins.IsNew(KEY_INPUT_RETURN)) { transform_.pos = param_.startPos; }
	
	if (GetJoypadNum() == 1) {
		InputManager::JOYPAD_IN_STATE padState = ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);
		dir = ins.GetDirectionXZAKey(padState.AKeyLX, padState.AKeyLY);

	}
		bool KeyDash = ins.IsActionNew(InputManager::ACTION::AVOID_DASH);

		// ダッシュ入力のリセット判定
		if (!KeyDash)
		{
			// キーが一度でも離されたらダッシュ入力を再度有効化
			isDashEnable_ = true;
		}

		// フラグが true の場合のみダッシュ判定を有効にする
		if (isDashEnable_ && KeyDash)
		{
			IsDash = true;
		}

	return dir;
}

void Player::MoveDirection(const VECTOR& dir, float speed)
{
	if (AsoUtility::EqualsVZero(dir)) return;

	moveSpeed_ = speed;
	Quaternion cameraRot = scnMng_.GetCamera()->GetQuaRotY();
	moveDir_ = Quaternion::PosAxis(cameraRot, dir);
	movePow_ = VScale(moveDir_, moveSpeed_);
	//transform_.pos = VAdd(transform_.pos, movePow_);
}

void Player::UpdateIdle(void)
{
	auto& ins = InputManager::GetInstance();

	bool IsAttack = ins.IsActionTrgDown(InputManager::ACTION::ATTACK);
	bool IsParry = ins.IsActionTrgDown(InputManager::ACTION::PARRY);
	bool IsUlt = ins.IsActionTrgDown(InputManager::ACTION::ULTIMET);

	// 攻撃優先（クリック）
	if (IsAttack)
	{
		attackStep_ = GetStartAttackStep(); // 通常は1段目、猶予中は続きの段から
		ChangeState(STATE::ATTACK);
		return;
	}

	// パリィ優先（Spaceキー）
	if (IsParry && mainWeaponType_ != WEAPON_TYPE::GREAT_SWORD)
	{
		ChangeState(STATE::PARRY);
		return;
	}
	else if (IsParry && mainWeaponType_ == WEAPON_TYPE::GREAT_SWORD)
	{
		ChangeState(STATE::CHARGE);
		return;
	}

	// 必殺技
	if (IsUlt && ultGage_ >= ULT_MAX)
	{
		ChangeState(STATE::PREV_ULT_ATTACK);
		return;
	}

	// 移動
	bool isDash = false;
	VECTOR dir = GetInputDirection(isDash);
	if (AsoUtility::EqualsVZero(dir))return;
	if (isDash)
	{
		// 敵の攻撃前状態による警告を受けている場合は、ダッシュではなく回避を発動！
		if (isWarning_)
		{
			ChangeState(STATE::AVOID);
			return;
		}

		ChangeState(STATE::RUN);
		return;
	}
	else if(!isDash)
	{
		ChangeState(STATE::WALK);
		return;
	}
}

void Player::UpdateWalk(void)
{
	auto& ins = InputManager::GetInstance();

	bool IsAttack = ins.IsActionTrgDown(InputManager::ACTION::ATTACK);
	bool IsParry = ins.IsActionTrgDown(InputManager::ACTION::PARRY);
	bool IsUlt = ins.IsActionTrgDown(InputManager::ACTION::ULTIMET);

	if (IsAttack)
	{
		attackStep_ = GetStartAttackStep(); // 通常は1段目、猶予中は続きの段から
		ChangeState(STATE::ATTACK);
		return;
	}

	if (IsParry && mainWeaponType_ != WEAPON_TYPE::GREAT_SWORD)
	{
		ChangeState(STATE::PARRY);
		return;
	}
	else if (IsParry && mainWeaponType_ == WEAPON_TYPE::GREAT_SWORD)
	{
		ChangeState(STATE::CHARGE);
		return;
	}
	// 必殺技
	if (IsUlt && ultGage_ >= ULT_MAX)
	{
		ChangeState(STATE::PREV_ULT_ATTACK);
		return;
	}

	bool isDash = false;
	VECTOR dir = GetInputDirection(isDash);
	if (AsoUtility::EqualsVZero(dir))
	{
		ChangeState(STATE::IDLE);
		return;
	}

	if (isDash)
	{
		// 敵の攻撃前状態による警告を受けている場合は、ダッシュではなく回避を発動！
		if (isWarning_)
		{
			ChangeState(STATE::AVOID);
			return;
		}

		ChangeState(STATE::RUN);
		return;
	}

	MoveDirection(dir, style_.walkSpeed);
}

void Player::UpdateRun(void)
{
	auto& ins = InputManager::GetInstance();

	bool IsAttack = ins.IsActionTrgDown(InputManager::ACTION::ATTACK);
	bool IsParry = ins.IsActionTrgDown(InputManager::ACTION::PARRY);
	bool IsUlt = ins.IsActionTrgDown(InputManager::ACTION::ULTIMET);

	if (IsAttack)
	{
		attackStep_ = 0; // ダッシュ攻撃から開始
		ChangeState(STATE::ATTACK);
		return;
	}

	if (IsParry && mainWeaponType_ != WEAPON_TYPE::GREAT_SWORD)
	{
		ChangeState(STATE::PARRY);
		return;
	}
	else if (IsParry && mainWeaponType_ == WEAPON_TYPE::GREAT_SWORD)
	{
		ChangeState(STATE::CHARGE);
		return;
	}

	if (IsUlt && ultGage_ >= ULT_MAX)
	{
		ChangeState(STATE::PREV_ULT_ATTACK);
		return;
	}

	bool isDash = false;
	VECTOR dir = GetInputDirection(isDash);
	if (AsoUtility::EqualsVZero(dir))
	{
		ChangeState(STATE::IDLE);
		return;
	}

	if (!isDash)
	{
		ChangeState(STATE::WALK);
		return;
	}

	MoveDirection(dir, style_.dashSpeed);
}

void Player::UpdateAvoid(void)
{
	auto& ins = InputManager::GetInstance();

	bool IsAttack = ins.IsActionTrgDown(InputManager::ACTION::ATTACK);
	bool IsParry = ins.IsActionTrgDown(InputManager::ACTION::PARRY);
	bool IsUlt = ins.IsActionTrgDown(InputManager::ACTION::ULTIMET);

	// 攻撃優先（クリック）
	if (IsAttack)
	{
		attackStep_ = GetStartAttackStep(); // 通常は1段目、猶予中は続きの段から
		ChangeState(STATE::ATTACK);
		return;
	}

	// パリィ優先（Spaceキー）
	if (IsParry && mainWeaponType_ != WEAPON_TYPE::GREAT_SWORD)
	{
		ChangeState(STATE::PARRY);
		return;
	}
	else if (IsParry && mainWeaponType_ == WEAPON_TYPE::GREAT_SWORD)
	{
		ChangeState(STATE::CHARGE);
		return;
	}

	// 必殺技
	if (IsUlt && ultGage_ >= ULT_MAX)
	{
		ChangeState(STATE::PREV_ULT_ATTACK);
		return;
	}

	bool isDash = false;
	VECTOR dir = GetInputDirection(isDash);
	MoveDirection(dir, style_.dashSpeed);

	if (!animController_->IsEnd())return;
	
	if (AsoUtility::EqualsVZero(dir))
	{
		ChangeState(STATE::IDLE);
		return;
	}

	if (!AsoUtility::EqualsVZero(dir))
	{
		ChangeState(isDash ? STATE::RUN : STATE::WALK);
		return;
	}
}

void Player::UpdateAttack(void)
{	
	// 攻撃中は武器の当たり判定を有効化
	weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, true);

	if (attackStep_ == 0)
	{
		VECTOR forward = Quaternion::PosAxis(transform_.quaRot, AsoUtility::DIR_F);
		VECTOR attackMove = VScale(forward, style_.attackMove);
		transform_.pos = VAdd(transform_.pos, attackMove);
	}

	auto& ins = InputManager::GetInstance();

	bool IsAttack = ins.IsActionTrgDown(InputManager::ACTION::ATTACK);
	bool IsParry = ins.IsActionTrgDown(InputManager::ACTION::PARRY);
	bool IsUlt = ins.IsActionTrgDown(InputManager::ACTION::ULTIMET);

	bool isDash = false;
	VECTOR dir = GetInputDirection(isDash);

	// ダッシュで攻撃をキャンセル
	if (isDash)
	{
		attackStep_ = 0;
		hasComboInput_ = false;
		ResetCombo();
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, false);

		// 敵の攻撃前状態による警告を受けている場合は、ダッシュではなく回避を発動！
		if (isWarning_)
		{
			ChangeState(STATE::AVOID);
			return;
		}

		ChangeState(STATE::RUN);
		return;
	}

	// 攻撃中もパリィが出せるように
	if (IsParry && mainWeaponType_ != WEAPON_TYPE::GREAT_SWORD)
	{
		attackStep_ = 0;
		hasComboInput_ = false;
		ResetCombo();
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, false);
		ChangeState(STATE::PARRY);
		return;
	}
	else if (IsParry && mainWeaponType_ == WEAPON_TYPE::GREAT_SWORD)
	{
		attackStep_ = 0;
		hasComboInput_ = false;
		ResetCombo();
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, false);
		ChangeState(STATE::CHARGE);
		return;
	}

	// 必殺技
	if (IsUlt && ultGage_ >= ULT_MAX)
	{
		attackStep_ = 0;
		hasComboInput_ = false;
		ResetCombo();
		ChangeState(STATE::PREV_ULT_ATTACK);
		return;
	}

	// 攻撃モーション中にクリックされたら先行入力フラグを立てる
	if (IsAttack && attackStep_ < style_.comboMax)
	{
		hasComboInput_ = true;
	}

	// 攻撃アニメーションが終わるまで他の行動を遮断
	// 現在の攻撃アニメーションが終了したタイミングの処理
	if (animController_->IsEnd())
	{
		// 攻撃終了時は判定をオフにする
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, false);

		// 先行入力があり、かつ3段目未満であれば次のコンボへ
		if (hasComboInput_ && attackStep_ < style_.comboMax)
		{
			attackStep_++;
			ChangeState(STATE::ATTACK); // 次の攻撃アニメーションを再生
		}
		else
		{
			// 先行入力がなくても、最終段でなければ猶予時間の間はコンボを保持する
			// （猶予中に攻撃すると続きの段から始まり、切れると UpdateComboTimer でリセットされる）
			if (attackStep_ >= 1 && attackStep_ < style_.comboMax)
			{
				lastAttackStep_ = attackStep_;
				comboTimer_ = style_.comboGraceTime;
			}
			else
			{
				// ダッシュ攻撃や最終段まで出し切った場合は、猶予なしでリセット
				ResetCombo();
			}

			attackStep_ = 0;
			hasComboInput_ = false;
			ChangeState(STATE::IDLE);
		}
	}
}

void Player::UpdateParry(void)
{
	bool isDash = false;
	VECTOR dir = GetInputDirection(isDash);

	if (isParry_)
	{
		ChangeState(STATE::PARRYED);
	}

	// 移動
	if (isDash)
	{
		// 敵の攻撃前状態による警告を受けている場合は、ダッシュではなく回避を発動！
		if (isWarning_)
		{
			ChangeState(STATE::AVOID);
			return;
		}

		ChangeState(STATE::RUN);
		return;
	}

	// パリィアニメーションが終わるまで他の行動を遮断
	if (animController_->IsEnd())
	{
		ChangeState(STATE::IDLE);
	}
}

void Player::UpdateParryed(void)
{
	// パリィ後の後退処理
	if (parryedBackSpeed_ > 0.0f)
	{
		// プレイヤーが向いている正面の「逆方向（背面）」を計算
		VECTOR forward = Quaternion::PosAxis(transform_.quaRot, AsoUtility::DIR_F);
		VECTOR backMove = VScale(forward, -parryedBackSpeed_);

		// 座標に加算
		transform_.pos = VAdd(transform_.pos, backMove);

		// 勢いを少しずつ減衰させる（摩擦）
		parryedBackSpeed_ *= 0.8f;

		if (parryedBackSpeed_ < 0.1f)
		{
			parryedBackSpeed_ = 0.0f;
		}
	}

	auto& ins = InputManager::GetInstance();

	bool IsAttack = ins.IsActionTrgDown(InputManager::ACTION::ATTACK);

	// 攻撃モーション中にクリックされたら先行入力フラグを立てる（最大3段目まで）
	if (IsAttack)
	{
		hasComboInput_ = true;
	}

	if (animController_->IsEnd())
	{
		ChangeState(STATE::IDLE);
	}

	if (hasComboInput_)
	{
		hasComboInput_ = false;
		ChangeState(STATE::PARRYATTACK); // 次の攻撃アニメーションを再生
	}
}

void Player::UpdateParryAttack(void)
{
	// 攻撃中は武器の当たり判定を有効化
	weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, true);

	VECTOR forward = Quaternion::PosAxis(transform_.quaRot, AsoUtility::DIR_F);
	VECTOR attackMove = VScale(forward, style_.parryAttackMove);
	transform_.pos = VAdd(transform_.pos, attackMove);

	// パリィアニメーションが終わるまで他の行動を遮断
	if (animController_->IsEnd())
	{
		// 攻撃終了時は判定をオフにする
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, false);

		ChangeState(STATE::IDLE);
	}
}

void Player::UpdatePrevUltAttack(void)
{
	// パリィアニメーションが終わるまで他の行動を遮断
	if (animController_->IsEnd())
	{
		ChangeState(STATE::ULT_ATTACK);
	}
}

void Player::UpdateUltAttack(void)
{
	// 攻撃中は武器の当たり判定を有効化
	weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, true);

	// 共通化した斬撃発生処理を呼び出す
	CreateSlash();

	// パリィアニメーションが終わるまで他の行動を遮断
	if (animController_->IsEnd())
	{
		// 攻撃終了時は判定をオフにする
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, false);

		ChangeState(STATE::IDLE);
	}
}

void Player::UpdateDamage(void)
{
	if (animController_->IsEnd())
	{
		ChangeState(STATE::IDLE);
	}
}

void Player::UpdateDie(void)
{
	if (animController_->IsEnd())
	{
		ChangeState(STATE::END);
	}
}

void Player::UpdateEnd(void)
{
	isDead_ = true;
}

void Player::UpdateCharge(void)
{
	auto& ins = InputManager::GetInstance();
	const bool isHoldingParry = ins.IsActionNew(InputManager::ACTION::PARRY);
	auto* eff = EffekseerEffect::GetInstance();

	if (animController_->IsEnd())
	{
		PlayAnim(ANIM_TYPE::CHARGING, true);
	}

	// 溜め時間の加算と段階更新
	chargeTime_ += scnMng_.GetDeltaTime();
	int nextLevel = static_cast<int>(chargeTime_ / CHARGE_STAGE_TIME);
	if (nextLevel > CHARGE_MAX_LEVEL)
	{
		nextLevel = CHARGE_MAX_LEVEL;
	}

	if (nextLevel != chargeLevel_)
	{
		chargeLevel_ = nextLevel;
		
		// 1?3段階に到達したタイミングで対応する charge01?03 を再生
		if (eff && chargeLevel_ >= 1 && chargeLevel_ <= 3)
		{
			const VECTOR scl = VGet(18.0f, 18.0f, 18.0f); // エフェクトの基準スケールに合わせて調整
			const VECTOR rot = VGet(0.0f, transform_.rot.y, 0.0f);
			eff->ChargeEffectStart(chargeLevel_, transform_.pos, scl, rot);
			SoundManager::GetInstance()->PlaySE(SoundID::SE_CHARGE);
		}
	}

	// 溜め中はプレイヤーの座標へ追従
	if (eff && eff->IsChargeEffectPlaying())
	{
		const VECTOR rot = VGet(0.0f, transform_.rot.y, 0.0f);
		eff->ChargeEffectUpdate(transform_.pos, rot);
	}

	// 回避・ダッシュで溜めをキャンセルしたい場合
	bool isDash = false;
	GetInputDirection(isDash);
	if (isDash)
	{
		if (eff) { eff->ChargeEffectStop(); }
		chargeTime_ = 0.0f;
		chargeLevel_ = 0;
		ChangeState(isWarning_ ? STATE::AVOID : STATE::RUN);
		return;
	}

	// ボタンを離したら溜め斬りを発動（一瞬だけ押して離した場合も最低0/1段階として攻撃）
	if (!isHoldingParry)
	{
		if (eff) { eff->ChargeEffectStop(); }
		if (chargeLevel_ < 1)
		{
			chargeLevel_ = 1;
		}
		ChangeState(STATE::CHARGE_ATTACK);
	}
}

void Player::UpdateChargeAttack(void)
{
	weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, true);

	// 溜め段階に応じた前進量（必要に応じて調整）
	VECTOR forward = Quaternion::PosAxis(transform_.quaRot, AsoUtility::DIR_F);
	const float moveStep = style_.parryAttackMove * (0.8f + 0.35f * static_cast<float>(chargeLevel_));
	//transform_.pos = VAdd(transform_.pos, VScale(forward, moveStep));

	if (animController_->IsEnd())
	{
		weaponManager_->SetAttackEnable(WEAPON_SLOT::RIGHT_HAND, false);
		chargeTime_ = 0.0f;
		chargeLevel_ = 0;
		ChangeState(STATE::IDLE);
	}
}

void Player::DelayRotate(void)
{
	// 攻撃中、またはパリィ攻撃中などは、LookAtで向いた方向を維持するため自動回転をさせない
	if (currentState_ == STATE::ATTACK ||
		currentState_ == STATE::PARRYATTACK ||
		currentState_ == STATE::CHARGE ||
		currentState_ == STATE::CHARGE_ATTACK ||
		currentState_ == STATE::DAMAGE)
	{
		return;
	}

	CharactorBase::DelayRotate();
}

void Player::SyncShieldWithMainWeapon(void)
{
	if (!weaponManager_)
	{
		return;
	}

	if (mainWeaponType_ == WEAPON_TYPE::SWORD)
	{
		if (subHandle_ == -1)
		{
			subHandle_ = LoadWeaponModel(WEAPON_TYPE::SHIELD);
		}

		const auto& currentLeft = weaponManager_->GetWeapon(WEAPON_SLOT::LEFT_HAND);
		if (!currentLeft || currentLeft->GetType() != WEAPON_TYPE::SHIELD)
		{
			EquipFromTable(WEAPON_TYPE::SHIELD, subHandle_);
		}
	}
	else
	{
		const auto& currentLeft = weaponManager_->GetWeapon(WEAPON_SLOT::LEFT_HAND);
		if (currentLeft && currentLeft->GetType() == WEAPON_TYPE::SHIELD)
		{
			weaponManager_->UnequipWeapon(WEAPON_SLOT::LEFT_HAND);
		}
	}
}

void Player::UpdateMoveSE(bool isWalk, bool isRun, float volumeScale)
{
	auto* sound = SoundManager::GetInstance();
	if (!sound) return;

	if (isWalk && volumeScale > 0.01f)
	{
		sound->StopLoopSEHandle(runSeHandle_);
		sound->PlayLoopSEHandle(walkSeHandle_, volumeScale);
	}
	else if (isRun && volumeScale > 0.01f)
	{
		sound->StopLoopSEHandle(walkSeHandle_);
		sound->PlayLoopSEHandle(runSeHandle_, volumeScale);
	}
	else
	{
		sound->StopLoopSEHandle(walkSeHandle_);
		sound->StopLoopSEHandle(runSeHandle_);
	}
}

void Player::UpdateProcessPost(void)
{
	if (isDead_) return;

	// アニメーションの経過フレームを進める（AnimationController と同じ時間の進め方）
	auto speedIt = animSpeeds_.find(currentAnimId_);
	if (speedIt != animSpeeds_.end())
	{
		motionFrame_ += scnMng_.GetDeltaTime() * speedIt->second;
	}
	// ルートモーション：アニメーションでルートボーンが動いた分だけ、座標も移動する
	// （武器や攻撃判定の位置は、この後で更新するので、移動後の位置に合う）
	UpdateRootMotion();

	// 攻撃判定が出ているフレームかを調べて、武器・体の部位の判定を切り替える
	UpdateHitWindow();

	weaponManager_->Update();

	// 剣（RIGHT_HAND）への斬撃エフェクト追従
	auto* eff = EffekseerEffect::GetInstance();
	if (eff)
	{
		const auto& weapon = weaponManager_->GetWeapon(WEAPON_SLOT::RIGHT_HAND);
		const bool isWeaponAttackActive =
			(currentState_ == STATE::ULT_ATTACK || currentState_ == STATE::PARRYATTACK ||
				currentState_ == STATE::PREV_ULT_ATTACK) &&
			weapon && weapon->IsAttackEnable();

		if (isWeaponAttackActive)
		{
			VECTOR bladePos = transform_.pos;
			if (const auto* cap = dynamic_cast<const ColliderCapsule*>(weapon->GetCollider()))
			{
				bladePos = cap->GetCenter();
			}

			// プレイヤーの向きに合わせた回転（必要に応じてエフェクト側の基準角に合わせて調整）
			VECTOR rot = VGet(0.0f, transform_.rot.y, 0.0f);

			if (!eff->IsSlashLightPlaying())
			{
				eff->SlashLightStart(bladePos, VGet(10.0f, 10.0f, 10.0f), rot);
			}
			else
			{
				eff->SlashLightUpdate(bladePos, rot);
			}
		}
		else
		{
			eff->SlashLightStop();
		}
		// 大剣の溜め斬り中は武器（大剣）に ChargeSlash.efkefc を追従
		const bool isChargeSlashActive =
			(currentState_ == STATE::CHARGE_ATTACK) &&
			weapon && weapon->IsAttackEnable();

		if (isChargeSlashActive)
		{
			VECTOR bladePos = transform_.pos;
			if (const auto* cap = dynamic_cast<const ColliderCapsule*>(weapon->GetCollider()))
			{
				bladePos = cap->GetCenter();
			}

			VECTOR rot = VGet(0.0f, transform_.rot.y, 0.0f);

			if (!eff->IsChargeSlashPlaying())
			{
				// 溜め段階（chargeLevel_）に応じてスケールを変えたい場合はここも調整可能
				eff->ChargeSlashStart(bladePos, VGet(10.0f, 10.0f, 10.0f), rot);
			}
			else
			{
				eff->ChargeSlashUpdate(bladePos, rot);
			}
		}
		else
		{
			eff->ChargeSlashStop();
		}
	}

	// 歩行・走行SEの更新（生存中のみ）
	const bool isWalk = (currentState_ == STATE::WALK);
	const bool isRun = (currentState_ == STATE::RUN);

	if (isEventLocked_)
	{
		UpdateMoveSE(false, false, 0.0f);
	}
	else
	{
		const bool isWalk = (currentState_ == STATE::WALK);
		const bool isRun = (currentState_ == STATE::RUN);
		UpdateMoveSE(isWalk, isRun, 1.0f);
	}
}

void Player::DrawDegug(void)
{
	// 所有しているコライダの描画
	for (const auto& own : ownColliders_)
	{
		own.second->Draw();
	}
	
}

void Player::InitTransform(void)
{
	transform_.scl = { param_.scale, param_.scale, param_.scale };
	transform_.quaRot = Quaternion::Identity();
	VECTOR dir = AsoUtility::VNormalize(VGet(sinf(90), 0.0f, cosf(90)));
	transform_.quaRot = Quaternion::LookRotation(dir);
	transform_.quaRotLocal = Quaternion::Identity();
	transform_.quaRotLocal = Quaternion::Euler(PLAYER_DEFAULT_ROT_LOCAL);
	transform_.pos = param_.startPos;
	transform_.localPos = param_.localPos;
	transform_.Update();

	weaponManager_->Init(transform_.modelId);

	// メイン武器・サブ武器を装備（装着位置などは weapon_param.csv）
	EquipFromTable(mainWeaponType_, mainHandle_);
	EquipFromTable(subWeaponType_, subHandle_);

	SyncShieldWithMainWeapon();
}

void Player::EquipFromTable(WEAPON_TYPE type, int modelHandle)
{
	if (type == WEAPON_TYPE::NONE || modelHandle == -1)
	{
		return;
	}

	auto weapon = CreateWeapon(type);
	if (!weapon)
	{
		return;
	}

	const WeaponParam wp = PlayerDataTable::GetWeaponParam(WeaponTypeToName(type));

	weaponManager_->EquipWeapon(
		SlotFromName(wp.slot),
		weapon,
		modelHandle, wp.attachFrame,
		VGet(wp.scale, wp.scale, wp.scale),
		wp.localPos, wp.localRot
	);
}

void Player::InitCollider(void)
{
	// 主に地面との衝突で使用する線分コライダ
	ColliderLine* colLine = new ColliderLine(
		ColliderBase::TAG::PLAYER, &transform_,
		VGet(0.0f, param_.lineTopY, 0.0f), AsoUtility::VECTOR_ZERO);
	ownColliders_.emplace(static_cast<int>(COLLIDER_TYPE::LINE), colLine);

	// 主に壁や木などの衝突で仕様するカプセルコライダ
	ColliderCapsule* colCapsule = new ColliderCapsule(
		ColliderBase::TAG::PLAYER, &transform_,
		VGet(0.0f, param_.capsuleTopY, 0.0f), VGet(0.0f, param_.capsuleDownY, 0.0f),
		param_.capsuleRadius);
	ownColliders_.emplace(static_cast<int>(COLLIDER_TYPE::CAPSULE), colCapsule);
}

void Player::InitAnimation(void)
{
	animController_ = std::make_shared<AnimationController>(transform_.modelId);

	// 全武器共通のアニメーションを、1回だけ登録する
	RegisterCommonAnims();

	// 今のメイン武器の専用アニメーションだけを登録する
	// （他の武器の分は、持ち替える時に登録する。起動時のメモリと読み込み時間を減らすため）
	RegisterWeaponAnims(mainWeaponType_);

	// 今のメイン武器の分のアニメを再生する
	animOffset_ = GetAnimOffset(mainWeaponType_);
	PlayAnim(ANIM_TYPE::IDLE);

	//// 持ち替えで使う全ての武器の分を、あらかじめ登録しておく（共通アニメ + 武器専用アニメ。同名は武器専用が優先）
	//// 武器ごとに、アニメーション番号を GetAnimOffset の分だけずらして登録する。
	//// 持ち替えの時に読み込み直さずに済み、再生する番号を切り替えるだけで動きが変わる
	//std::vector<std::string> weaponNames = PlayerDataTable::GetAnimWeaponNames();
	//if (std::find(weaponNames.begin(), weaponNames.end(), param_.mainWeapon) == weaponNames.end())
	//{
	//	// メイン武器の行が player_anim.csv に無くても、共通アニメだけは登録する
	//	weaponNames.push_back(param_.mainWeapon);
	//}

	//for (const auto& weaponName : weaponNames)
	//{
	//	const WEAPON_TYPE weaponType = NameToWeaponType(weaponName);
	//	if (weaponType == WEAPON_TYPE::NONE)
	//	{
	//		// 武器として解釈できない名前は無視
	//		continue;
	//	}

	//	const int offset = GetAnimOffset(weaponType);

	//	for (const auto& anim : PlayerDataTable::GetAnims(weaponName))
	//	{
	//		auto it = NAME_TO_ANIM.find(anim.name);
	//		if (it == NAME_TO_ANIM.end())
	//		{
	//			// CSVに書いたが対応表に無い名前は無視
	//			continue;
	//		}

	//		animController_->Add(static_cast<int>(it->second) + offset, anim.speed,
	//			Application::PATH_MODEL + anim.path);

	//		// 経過フレームを数えるために、再生速度を覚えておく
	//		animSpeeds_[static_cast<int>(it->second) + offset] = anim.speed;

	//		// ルートモーションの設定（player_anim.csv の rootMotion 列）
	//		animRootMotion_[static_cast<int>(it->second) + offset] = ParseRootMotion(anim.rootMotion);
	//	}
	//}
}

void Player::RegisterAnim(int id, const PlayerAnimData& anim)
{

	// 同じファイル・同じ設定のアニメーションが登録済みなら、読み込まずに、その番号へ読み替えるだけにする
	// （共通アニメを武器ごとに読み直したり、同じファイルを指す別の行を何度も読んだりしないため）
	const std::string key = anim.path + "|" + std::to_string(anim.speed) + "|" + anim.rootMotion;

	auto it = animFileToId_.find(key);
	if (it != animFileToId_.end())
	{
		animAlias_[id] = it->second;
		return;
	}

	animController_->Add(id, anim.speed, Application::PATH_MODEL + anim.path);

	// 経過フレームを数えるための再生速度と、ルートモーションの設定
	animSpeeds_[id] = anim.speed;
	animRootMotion_[id] = ParseRootMotion(anim.rootMotion);

	registeredAnimIds_.insert(id);
	animFileToId_[key] = id;

}

void Player::RegisterCommonAnims(void)
{

	if (isCommonAnimRegistered_)
	{
		return;
	}
	isCommonAnimRegistered_ = true;

	// 共通アニメは、番号のずらしなし（武器の種類 NONE の分）で登録する
	for (const auto& anim : PlayerDataTable::GetAnims("COMMON"))
	{
		ANIM_TYPE type;
		if (!FindAnimType(anim.name, type))
		{
			// CSVに書いたが対応表に無い名前は無視
			continue;
		}

		RegisterAnim(static_cast<int>(type), anim);
	}

}

void Player::RegisterWeaponAnims(WEAPON_TYPE type)
{

	if (type == WEAPON_TYPE::NONE || registeredWeapons_.count(static_cast<int>(type)) > 0)
	{
		return;
	}
	registeredWeapons_.insert(static_cast<int>(type));

	// 共通アニメが未登録の場合に備えて
	RegisterCommonAnims();

	const int offset = GetAnimOffset(type);
	const std::vector<PlayerAnimData> commonAnims = PlayerDataTable::GetAnims("COMMON");

	for (const auto& anim : PlayerDataTable::GetAnims(WeaponTypeToName(type)))
	{
		// 共通アニメと同じ内容のものは登録しない（再生する時に、共通のアニメを使う）
		bool isSameAsCommon = false;
		for (const auto& common : commonAnims)
		{
			if (common.name == anim.name && common.path == anim.path &&
				common.speed == anim.speed && common.rootMotion == anim.rootMotion)
			{
				isSameAsCommon = true;
				break;
			}
		}
		if (isSameAsCommon)
		{
			continue;
		}

		ANIM_TYPE animType;
		if (!FindAnimType(anim.name, animType))
		{
			continue;
		}

		RegisterAnim(static_cast<int>(animType) + offset, anim);
	}

}

int Player::ResolveAnimId(ANIM_TYPE type) const
{

	const int typeId = static_cast<int>(type);

	// 装備中の武器の専用アニメ（同じファイルを登録済みの番号があれば、そちらへ読み替え）
	const int weaponId = typeId + animOffset_;
	auto alias = animAlias_.find(weaponId);
	if (alias != animAlias_.end())
	{
		return alias->second;
	}
	if (registeredAnimIds_.count(weaponId) > 0)
	{
		return weaponId;
	}

	// 武器専用が無ければ、共通のアニメ
	alias = animAlias_.find(typeId);
	if (alias != animAlias_.end())
	{
		return alias->second;
	}
	return typeId;

}

void Player::PlayAnim(ANIM_TYPE type)
{
	currentAnimId_ = ResolveAnimId(type);
	motionFrame_ = 0.0f;
	++animPlaySerial_;
	animController_->Play(currentAnimId_);
}

void Player::PlayAnim(ANIM_TYPE type, bool isLoop)
{
	currentAnimId_ = ResolveAnimId(type);
	motionFrame_ = 0.0f;
	++animPlaySerial_;
	animController_->Play(currentAnimId_, isLoop);
}

int Player::GetAnimOffset(WEAPON_TYPE type)
{
	return static_cast<int>(type) * ANIM_ID_STRIDE;
}

bool Player::CanChangeWeapon(void) const
{
	// 攻撃・回避・パリィ・被ダメージ中などは、アニメーションが武器ごとに違うので持ち替えない
	if (isDead_)
	{
		return false;
	}

	return currentState_ == STATE::IDLE ||
		currentState_ == STATE::WALK ||
		currentState_ == STATE::RUN;
}

bool Player::ChangeMainWeapon(WEAPON_TYPE type)
{

	if (type == WEAPON_TYPE::NONE || type == mainWeaponType_ || !CanChangeWeapon())
	{
		return false;
	}

	// 新しい武器のモデルを先に用意する（読み込めなければ、何も変えずに終わる）
	const int newHandle = LoadWeaponModel(type);
	if (newHandle == -1)
	{
		return false;
	}

	// 今のメイン武器を外して、モデルを削除する
	const WeaponParam oldParam =
		PlayerDataTable::GetWeaponParam(WeaponTypeToName(mainWeaponType_));
	weaponManager_->UnequipWeapon(SlotFromName(oldParam.slot));
	if (mainHandle_ != -1)
	{
		MV1DeleteModel(mainHandle_);
	}

	// 新しい武器に切り替える
	mainHandle_ = newHandle;
	mainWeaponType_ = type;
	param_.mainWeapon = WeaponTypeToName(type);

	// 動きのパラメータ（歩く速さ・コンボ段数など）は、武器ごとの値へ
	style_ = PlayerDataTable::GetStyle(param_.mainWeapon);

	// モデル・攻撃判定・取り付け位置は weapon_param.csv の値で装備する
	EquipFromTable(type, mainHandle_);

	SyncShieldWithMainWeapon();

	// 持ち替えた直後に、武器を手の位置へ合わせておく（バッグを開いている間は更新されないため）
	weaponManager_->Update();

	// 新しい武器専用のアニメーションを登録し、オフセットを切り替える
	RegisterWeaponAnims(type);
	animOffset_ = GetAnimOffset(type);

	// コンボは持ち替えでリセットして、待機へ戻す
	ResetCombo();
	attackStep_ = 0;
	hasComboInput_ = false;
	ChangeState(STATE::IDLE);

	return true;
}

void Player::InitPost(void)
{
	/*EffekseerEffect::GetInstance()->CreateInstance();
	EffekseerEffect::GetInstance()->Init();*/
	// 必要なサウンドをロード
	SoundManager::GetInstance()->LoadSceneSound(LoadScene::GAME);

	auto* sound = SoundManager::GetInstance();
	if (sound)
	{
		walkSeHandle_ = sound->CreateLoopSEHandle(SoundID::SE_WALK);
		runSeHandle_ = sound->CreateLoopSEHandle(SoundID::SE_RUN);
	}

	hp_ = hpMax_ = param_.hp;;
	isDead_ = false;
	isParry_ = false;
	ChangeState(STATE::IDLE);
}