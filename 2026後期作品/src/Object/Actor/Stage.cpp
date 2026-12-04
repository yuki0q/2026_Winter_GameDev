#include "../../Utility/AsoUtility.h"
#include "../../Manager/ResourceManager.h"
#include "../../Manager/Resource.h"
#include "../../Manager/SceneManager.h"
#include "../../Manager/InputManager.h"
#include "../Collider/ColliderModel.h"
#include "Stage.h"

Stage::Stage(void)
	:
	ActorBase(),
	isDebug_(false)
{
}

Stage::~Stage(void)
{
}

void Stage::Update(void)
{
	UpdateDebug();
}

void Stage::UpdateDebug(void)
{
	auto const& ins = InputManager::GetInstance();
	int debugkey = ins.IsTrgDown(KEY_INPUT_1);
	if (debugkey && !isDebug_)
	{
		isDebug_ = true;
	}
	else if (debugkey && isDebug_)
	{
		isDebug_ = false;
	}
}

void Stage::Draw(void)
{
	ActorBase::Draw();

	if (!isDebug_)return;
	DrawDebug();
}

void Stage::DrawDebug(void)
{
	waypointGraph_.DrawDebug(true);
}

void Stage::Release(void)
{
	ActorBase::Release();
}

void Stage::InitLoad(void)
{
	// 描画用ステージモデル
	transform_.SetModel(resMng_.Load(ResourceManager::SRC::MAIN_STAGE).handleId_);
	// 当たり判定用モデル
	collStage_.SetModel(resMng_.Load(ResourceManager::SRC::MAIN_STAGE_COLLISION).handleId_);

	// ノードCSVとエッジCSVを読み込む（パスはプロジェクトに合わせて変更してください）
	waypointGraph_.LoadFromCsv("Data/CSV/WayPoint/stageNodes.csv", "Data/CSV/WayPoint/stageEdges.csv");
}

void Stage::InitTransform(void)
{
	transform_.scl = STAGE_DEFAULT_SCALE;
	transform_.quaRot = Quaternion::Identity();
	transform_.quaRotLocal = Quaternion::Identity();
	transform_.pos = STAGE_DEFAULT_POS;
	transform_.Update();

	collStage_.scl = STAGE_DEFAULT_SCALE;
	collStage_.quaRot = Quaternion::Identity();
	collStage_.quaRotLocal = Quaternion::Identity();
	collStage_.pos = STAGE_DEFAULT_POS;
	collStage_.Update();
}

void Stage::InitCollider(void)
{
	// DxLib側の衝突情報セットアップ
	MV1SetupCollInfo(collStage_.modelId);

	// モデルのコライダ
	ColliderModel* colModel =
		new ColliderModel(ColliderBase::TAG::STAGE, &collStage_);

	ownColliders_.emplace(static_cast<int>(COLLIDER_TYPE::MODEL), colModel);
}

void Stage::InitAnimation(void)
{
}

void Stage::InitPost(void)
{
}
