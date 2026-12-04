#pragma once
#include "ActorBase.h"
#include "../Common/Transform.h"
#include "../../Manager/WaypointGraph.h"

class Stage : public ActorBase
{
public:

	// 衝突判定種別
	enum class COLLIDER_TYPE
	{
		MODEL = 0,
		MAX,
	};

	Stage(void);
	virtual ~Stage(void);

	void Update(void)override;
	void UpdateDebug(void);
	void Draw(void)override;
	void Release(void)override;

	const WaypointGraph& GetWaypointGraph(void) const { return waypointGraph_; }
	void DrawDebug(void);

protected:

	// リソースロード
	void InitLoad(void)override;

	// 大きさ、回転、座標の初期化
	void InitTransform(void) override;

	// 衝突判定の初期化
	void InitCollider(void) override;

	// アニメーションの初期化
	void InitAnimation(void) override;

	// 初期化後の個別処理
	void InitPost(void)override;

private:

	static constexpr VECTOR STAGE_DEFAULT_POS = { 0.0f, 0.0f, 0.0f };

	static constexpr VECTOR STAGE_DEFAULT_SCALE = { 1.0f,1.0f,1.0f };

	// 当たり判定用モデル
	Transform collStage_;

	// 対象フレーム
	const std::vector<std::string> TARGET_FRAME_NAMES =
	{
	"Ground",
	};

	WaypointGraph waypointGraph_;
	bool isDebug_;
};

