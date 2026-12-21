#include <DxLib.h>
#include "../../Manager/SceneManager.h"
#include "../../Manager/ResourceManager.h"
#include "AnimationController.h"
#include <unordered_map>

AnimationController::AnimationController(int modelId)
	:
	modelId_(modelId),
	playType_(-1),
	playAnim_(),
	isLoop_(true)
{
}

AnimationController::~AnimationController(void)
{
}

void AnimationController::Add(int type, float speed, const std::string path)
{
	Animation animation;
	int preloadedHandle = ResourceManager::GetInstance().GetPreloadedAnimationModel(path);
	if (preloadedHandle != -1)
	{
		animation.model = preloadedHandle;
	}
	else
	{
		animation.model = MV1LoadModel(path.c_str());
		if (animation.model != -1)
		{
			loadedAnimModels_[path] = animation.model;
		}
	}
	animation.animIndex = -1;

	Add(type, speed, animation);
}

void AnimationController::AddInFbx(int type, float speed, int animIndex)
{
	Animation animation;
	animation.model = -1;
	animation.animIndex = animIndex;

	Add(type, speed, animation);
}

void AnimationController::Play(int type, bool isLoop)
{
	if (modelId_ == -1) return;

	auto it = animations_.find(type);
	if (it == animations_.end())
	{
		return;
	}

	if (playType_ == type)
	{
		// 同じアニメーションだったら再生を継続する
		return;
	}

	if (playType_ != -1)
	{
		// モデルからアニメーションを外す
		MV1DetachAnim(modelId_, playAnim_.attachNo);
	}

	// アニメーション種別を変更
	playType_ = type;
	playAnim_ = animations_[type];

	// 初期化
	playAnim_.step = 0.0f;

	// モデルにアニメーションを付ける
	if (playAnim_.model == -1)
	{
		// モデルと同じファイルからアニメーションをアタッチする
		playAnim_.attachNo = MV1AttachAnim(modelId_, playAnim_.animIndex);
	}
	else
	{
		// 別のモデルファイルからアニメーションをアタッチする
		// DxModelViewerを確認すること(大体0か1)
		int animIdx = 0;
		playAnim_.attachNo = MV1AttachAnim(modelId_, animIdx, playAnim_.model);
	}

	// アニメーション総時間の取得
	playAnim_.totalTime = MV1GetAttachAnimTotalTime(modelId_, playAnim_.attachNo);

	// アニメーションループ
	isLoop_ = isLoop;
}

void AnimationController::Update(void)
{
	if (modelId_ == -1 || playType_ == -1 || playAnim_.attachNo == -1) return;

	// 経過時間の取得
	float deltaTime = SceneManager::GetInstance().GetDeltaTime();

	// 再生
	playAnim_.step += (deltaTime * playAnim_.speed);

	// アニメーションが終了したら
	if (playAnim_.step > playAnim_.totalTime)
	{
		playAnim_.step = isLoop_ ? 0.0f : playAnim_.totalTime;
		//if (isLoop_)
		//{
		//	// ループ再生
		//	playAnim_.step = 0.0f;
		//}
		//else
		//{
		//	// ループしない
		//	playAnim_.step = playAnim_.totalTime;
		//}
	}

	// アニメーション設定
	MV1SetAttachAnimTime(modelId_, playAnim_.attachNo, playAnim_.step);

}

void AnimationController::Release(void)
{
	// 共有キャッシュに登録された外部FBXモデルをまとめて解放
	for (const auto& pair : loadedAnimModels_)
	{
		if (pair.second != -1)
		{
			MV1DeleteModel(pair.second);
		}
	}
	loadedAnimModels_.clear();

	animations_.clear();
	playType_ = -1;

}

int AnimationController::GetPlayType(void) const
{
	return playType_;
}

bool AnimationController::IsEnd(void) const
{

	bool ret = false;

	if (isLoop_)
	{
		// ループ設定されているなら、
		// 無条件で終了しないを返す
		return ret;
	}

	if (playAnim_.step >= playAnim_.totalTime)
	{
		// 再生時間を過ぎたらtrue
		return true;
	}

	return ret;

}

const AnimationController::Animation& AnimationController::GetPlayAnim(void) const
{
	return playAnim_;
}

void AnimationController::Add(int type, float speed, Animation& animation)
{
	animation.speed = speed;

	if (animations_.count(type) == 0)
	{
		// 追加
		animations_.emplace(type, animation);
	}
}
