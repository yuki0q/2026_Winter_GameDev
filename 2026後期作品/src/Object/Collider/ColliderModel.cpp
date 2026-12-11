#include "../../Utility/AsoUtility.h"
#include "ColliderModel.h"

ColliderModel::ColliderModel(TAG tag, const Transform* follow)
	:
	ColliderBase(SHAPE::MODEL, tag, follow),
	excludeFrameIds_()
{
}

ColliderModel::~ColliderModel(void)
{
}

void ColliderModel::AddExcludeFrameIds(const std::string& name)
{
	// フレーム数を取得
	int num = MV1GetFrameNum(follow_->modelId);
	for (int i = 0; i < num; i++)
	{
		// フレーム名称を取得
		std::string frameName = MV1GetFrameName(follow_->modelId, i);
		if (frameName.find(name) != std::string::npos)
		{
			// 除外フレームに追加
			
			excludeFrameIds_.push_back(i);
		}
	}
}

void ColliderModel::ClearExcludeFrame(void)
{
	excludeFrameIds_.clear();
}

bool ColliderModel::IsExcludeFrame(int frameIdx) const
{
	// 除外判定
	if (std::find(
		excludeFrameIds_.begin(),
		excludeFrameIds_.end(),
		frameIdx) != excludeFrameIds_.end())
	{
		// 除外に該当する
		return true;
	}
	return false;
}

void ColliderModel::AddTargetFrameIds(const std::string& name)
{
	// フレーム数を取得
	int num = MV1GetFrameNum(follow_->modelId);
	for (int i = 0; i < num; i++)
	{
		// フレーム名称を取得
		std::string frameName = MV1GetFrameName(follow_->modelId, i);
		if (frameName.find(name) != std::string::npos)
		{
			// 除外フレームに追加

			targetFrameIds_.push_back(i);
		}
	}
}

void ColliderModel::ClearTargetFrame(void)
{
	targetFrameIds_.clear();
}

bool ColliderModel::IsTargetFrame(int frameIdx) const
{
	// 対象フレーム判定
	if (std::find(
		targetFrameIds_.begin(),
		targetFrameIds_.end(),
		frameIdx) != targetFrameIds_.end())
	{
		// 対象に該当する
		return true;
	}
	return false;
}

MV1_COLL_RESULT_POLY ColliderModel::GetNearestHitPolyLine(const VECTOR& start, 
	const VECTOR& end, bool isExclude, bool isTarget) const
{
	MV1_COLL_RESULT_POLY ret = MV1_COLL_RESULT_POLY();

	if (follow_ == nullptr || follow_->modelId == -1)
	{
		return ret;
	}

	auto hits = MV1CollCheck_LineDim(
		follow_->modelId,
		-1,
		start,
		end
	);

	double minDist = DBL_MAX;

	for (int i = 0; i < hits.HitNum; i++)
	{
		const auto& hit = hits.Dim[i];

		if (isExclude && IsExcludeFrame(hit.FrameIndex))
		{
			continue;
		}

		if (isTarget && !targetFrameIds_.empty() && !IsTargetFrame(hit.FrameIndex))
		{
			continue;
		}

		double dist = AsoUtility::Distance(start, hit.HitPosition);
		if (dist < minDist)
		{
			minDist = dist;
			ret = hit;
		}
	}

	MV1CollResultPolyDimTerminate(hits);

	return ret;
}

VECTOR ColliderModel::GetPosPushBackAlongNormal(const MV1_COLL_RESULT_POLY& hitColPoly, int maxTryCnt, float pushDistance) const
{
	return {0.0f,0.0f,0.0f};
}
