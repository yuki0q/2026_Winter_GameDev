#pragma once
#include <DxLib.h>
#include <string>
#include <vector>

class TorchLightManager
{
public:

	struct TorchInfo
	{
		VECTOR pos;       // ライトを置くワールド座標（たいまつの炎位置）
		float range;      // 光の到達距離
		COLOR_F color;    // 光の色
		float flickerAmp; // ゆらぎ幅（0.0f で固定）
	};

	TorchLightManager(void) = default;
	~TorchLightManager(void) { Release(); }

	// 同時点灯する最大ライト数（DXライブラリの同時有効ライト上限を超えない値にする）
	void Init(int maxActiveLights = 4);
	void Release(void);

	// たいまつ位置を登録・クリア
	void ClearTorches(void);
	void AddTorch(const VECTOR& pos, float range = 600.0f,
		COLOR_F color = GetColorF(1.0f, 0.58f, 0.22f, 1.0f), float flickerAmp = 25.0f);

	// CSVからたいまつ情報を読み込む（stageFilter が空または "ALL" なら対象ステージ全件、指定時は一致行＋"ALL"）
	bool LoadFromCsv(const std::string& csvPath, const std::string& stageFilter = "ALL");

	// プレイヤー位置を基準に、近い順にライトを割り当てて更新する
	void Update(const VECTOR& playerPos, float deltaTime);

private:

	struct LightSlot
	{
		int handle = -1;
	};

	std::vector<TorchInfo> torches_;
	std::vector<LightSlot> lightSlots_;
	float time_ = 0.0f;
};

