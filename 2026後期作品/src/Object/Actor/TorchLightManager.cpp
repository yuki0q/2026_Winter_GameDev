#define NOMINMAX
#include "TorchLightManager.h"
#include "../../Manager/CsvLoader.h"
#include <algorithm>
#include <cmath>

void TorchLightManager::Init(int maxActiveLights)
{
	Release();

	if (maxActiveLights <= 0)
	{
		return;
	}

	lightSlots_.resize(static_cast<size_t>(maxActiveLights));
	for (auto& slot : lightSlots_)
	{
		// 初期位置は適当な座標でポイントライトハンドルを生成
		slot.handle = CreatePointLightHandle(
			VGet(0.0f, 0.0f, 0.0f),
			600.0f,
			0.0f,
			0.002f,
			0.0f
		);
		if (slot.handle != -1)
		{
			SetLightEnableHandle(slot.handle, FALSE);
		}
	}
}

void TorchLightManager::Release(void)
{
	for (auto& slot : lightSlots_)
	{
		if (slot.handle != -1)
		{
			DeleteLightHandle(slot.handle);
			slot.handle = -1;
		}
	}
	lightSlots_.clear();
	torches_.clear();
}

void TorchLightManager::ClearTorches(void)
{
	torches_.clear();
}

void TorchLightManager::AddTorch(const VECTOR& pos, float range, COLOR_F color, float flickerAmp)
{
	torches_.push_back({ pos, range, color, flickerAmp });
}

void TorchLightManager::Update(const VECTOR& playerPos, float deltaTime)
{
	time_ += deltaTime;

	if (lightSlots_.empty())
	{
		return;
	}

	// プレイヤーからの距離順でたいまつを並べるためのインデックス配列
	struct Candidate
	{
		size_t torchIndex;
		float distSq;
	};
	std::vector<Candidate> candidates;
	candidates.reserve(torches_.size());

	for (size_t i = 0; i < torches_.size(); ++i)
	{
		VECTOR diff = VSub(torches_[i].pos, playerPos);
		float distSq = VDot(diff, diff);
		candidates.push_back({ i, distSq });
	}

	std::sort(candidates.begin(), candidates.end(),
		[](const Candidate& a, const Candidate& b) {
			return a.distSq < b.distSq;
		});

	const size_t activeCount = std::min(lightSlots_.size(), candidates.size());

	for (size_t i = 0; i < lightSlots_.size(); ++i)
	{
		int handle = lightSlots_[i].handle;
		if (handle == -1)
		{
			continue;
		}

		if (i < activeCount)
		{
			const TorchInfo& torch = torches_[candidates[i].torchIndex];

			// たいまつごとの位相をずらして自然な炎のゆらぎを作る
			float phase = time_ * 7.5f + static_cast<float>(candidates[i].torchIndex) * 1.7f;
			float flicker = std::sinf(phase) * torch.flickerAmp;
			float currentRange = std::max(50.0f, torch.range + flicker);

			SetLightPositionHandle(handle, torch.pos);
			SetLightRangeAttenHandle(handle, currentRange, 0.0f, 0.002f, 0.0f);
			SetLightDifColorHandle(handle, torch.color);
			SetLightSpcColorHandle(handle, torch.color);
			SetLightEnableHandle(handle, TRUE);
		}
		else
		{
			SetLightEnableHandle(handle, FALSE);
		}
	}
}

bool TorchLightManager::LoadFromCsv(const std::string& csvPath, const std::string& stageFilter)
{
	ClearTorches();

	auto rows = CsvLoader::Load(csvPath);
	if (rows.empty())
	{
		return false;
	}

	bool loadedAny = false;

	for (const auto& r : rows)
	{
		// 最低でも stage, posX, posY, posZ の4列は必要
		if (r.size() < 4)
		{
			continue;
		}

		const std::string& stageName = r[0];
		if (!stageFilter.empty() && stageFilter != "ALL" &&
			stageName != stageFilter && stageName != "ALL")
		{
			continue;
		}

		float x = CsvLoader::ToFloat(r[1], 0.0f);
		float y = CsvLoader::ToFloat(r[2], 0.0f);
		float z = CsvLoader::ToFloat(r[3], 0.0f);

		float range = (r.size() >= 5) ? CsvLoader::ToFloat(r[4], 600.0f) : 600.0f;
		float red = (r.size() >= 6) ? CsvLoader::ToFloat(r[5], 1.0f) : 1.0f;
		float green = (r.size() >= 7) ? CsvLoader::ToFloat(r[6], 0.58f) : 0.58f;
		float blue = (r.size() >= 8) ? CsvLoader::ToFloat(r[7], 0.22f) : 0.22f;
		float flickerAmp = (r.size() >= 9) ? CsvLoader::ToFloat(r[8], 25.0f) : 25.0f;

		COLOR_F col = GetColorF(red, green, blue, 1.0f);
		AddTorch(VGet(x, y, z), range, col, flickerAmp);
		loadedAny = true;
	}

	return loadedAny;
}