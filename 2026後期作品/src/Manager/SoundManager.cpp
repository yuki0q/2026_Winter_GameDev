#include "SoundManager.h"

#include <DxLib.h>
#include <vector>
#include <algorithm>
#include "SoundTable.cpp"

SoundManager* SoundManager::instance_ = nullptr;

SoundManager::SoundManager(void)
{
	currentBgm_ = static_cast<SoundID>(-1);
	bgmVolume_ = 255;
	seVolume_ = 255;
	masterVolume_ = 255;
}

SoundManager::~SoundManager()
{
	// 念のため削除関数
	DeleteAll();
}

void SoundManager::Init(void)
{
	// 現在再生されているBGM
	currentBgm_ = static_cast<SoundID>(-1);

	bgmVolume_ = 255;		// bgm音量
	seVolume_ = 255;		// se音量
	masterVolume_ = 255;	// master音量
}

void SoundManager::LoadSceneSound(LoadScene scene)
{
	// 空のテーブルを用意
	const std::unordered_map<SoundID, std::string>* table = nullptr;

	// シーンで読み込みたいテーブルを切り替える
	switch (scene)
	{
	case LoadScene::SYSTEM: table = &SoundTable_System::Table; break;
	case LoadScene::TITLE: table = &SoundTable_Title::Table; break;
	case LoadScene::GAME:  table = &SoundTable_Game::Table; break;
	case LoadScene::CLEAR:  table = &SoundTable_Clear::Table; break;
	case LoadScene::GAMEOVER: table = &SoundTable_GameOver::Table; break;
	}

	// 存在しないテーブルを選んでいたら処理しない
	if (!table) return;

	for (auto& [id, path] : *table)
	{
		auto prevIt = handles_.find(id);
		if (prevIt != handles_.end() && prevIt->second != -1)
		{
			DeleteSoundMem(prevIt->second);
		}
		handles_[id] = LoadSoundMem(path.c_str());
	}
}

void SoundManager::DeleteSceneSound(LoadScene scene)
{
	for (int dupHandle : duplicatedHandles_)
	{
		if (dupHandle != -1)
		{
			StopSoundMem(dupHandle);
			DeleteSoundMem(dupHandle);
		}
	}
	duplicatedHandles_.clear();

	// 空のテーブルを用意
	const std::unordered_map<SoundID, std::string>* table = nullptr;

	// シーンで削除したいテーブルを切り替える
	switch (scene)
	{
	case LoadScene::SYSTEM: table = &SoundTable_System::Table; break;
	case LoadScene::TITLE: table = &SoundTable_Title::Table; break;
	case LoadScene::GAME:  table = &SoundTable_Game::Table; break;
	case LoadScene::CLEAR:  table = &SoundTable_Clear::Table; break;
	case LoadScene::GAMEOVER: table = &SoundTable_GameOver::Table; break;
	}

	// 存在しないテーブルを選んでいたら処理しない
	if (!table) return;

	// 指定したテーブルのサウンドを削除する
	for (auto& [id, _] : *table)
	{
		// IDからサウンドハンドルを抽出
		auto it = handles_.find(id);

		// サウンドが読み込まれているか？
		if (it != handles_.end())
		{
			// 削除する
			DeleteSoundMem(it->second);
			// 配列からも削除
			handles_.erase(it);
		}
	}
}

void SoundManager::PlayBGM(SoundID id)
{
	// IDからサウンドハンドルを抽出
	auto it = handles_.find(id);

	// サウンドが読み込まれているか？
	if (it == handles_.end())
		// 読み込まれていないので終了
		return;

	// 現在のBGMが同じならスキップ
	if (currentBgm_ == id && CheckSoundMem(it->second))
		return;

	// 別のBGMが再生中なら停止
	if (currentBgm_ != static_cast<SoundID>(-1))
		StopBGM();

	// BGMを更新
	currentBgm_ = id;

	// 実音量を計算
	int volume = static_cast<int>(bgmVolume_ * (masterVolume_ / 255.0f));

	// 音量を変更
	ChangeVolumeSoundMem(volume, it->second);

	// BGMなのでループ再生
	PlaySoundMem(it->second, DX_PLAYTYPE_LOOP, true);
}

void SoundManager::StopBGM()
{
	// 何も再生されていないなら何もしない
	if (currentBgm_ == static_cast<SoundID>(-1))
		return;

	// IDからサウンドハンドルを抽出
	auto it = handles_.find(currentBgm_);

	// サウンドが読み込まれているか？
	if (it != handles_.end())
		// 読み込まれているのでサウンドを止める
		StopSoundMem(it->second);

	// 現在のBGMを再生していない状態に更新
	currentBgm_ = static_cast<SoundID>(-1);
}

void SoundManager::PlaySE(SoundID id)
{
	// IDからサウンドハンドルを抽出
	auto it = handles_.find(id);


	// サウンドが読み込まれているか？
	if (it == handles_.end())
		// 読み込まれていないので終了
		return;

	// 実音量を計算
	int volume = static_cast<int>(seVolume_ * (masterVolume_ / 255.0f));

	// 音量を変更
	ChangeVolumeSoundMem(volume, it->second);

	// SEは複数同時再生を許可
	PlaySoundMem(it->second, DX_PLAYTYPE_BACK, true);
	//auto it = handles_.find(id);
	//if (it == handles_.end())
	//{
	//	OutputDebugStringA("[SoundManager] PlaySE: ID not found in handles_\n");
	//	return;
	//}

	//char buf[160];
	//std::snprintf(buf, sizeof(buf), "[SoundManager] PlaySE id=%d handle=%d\n",
	//	static_cast<int>(id), it->second);
	//OutputDebugStringA(buf);

	//if (it->second == -1) return;
	//// 実音量を計算
	//int volume = static_cast<int>(seVolume_ * (masterVolume_ / 255.0f));

	//// 音量を変更
	//ChangeVolumeSoundMem(volume, it->second);

	//// SEは複数同時再生を許可
	//PlaySoundMem(it->second, DX_PLAYTYPE_BACK, true);
}

void SoundManager::DeleteAll(void)
{

	for (int dupHandle : duplicatedHandles_)
	{
		if (dupHandle != -1)
		{
			StopSoundMem(dupHandle);
			DeleteSoundMem(dupHandle);
		}
	}
	duplicatedHandles_.clear();

	// サウンドが1つも読み込まれてないなら処理しない
	if (handles_.empty())
		return;

	// 全てのサウンドを検索
	for (auto& [id, handle] : handles_)
	{
		// エラーサウンドかをチェック
		if (CheckSoundMem(handle) != -1)
		{
			// 削除する
			DeleteSoundMem(handle);
		}
	}

	// 配列をクリア
	handles_.clear();
}

void SoundManager::SetBgmVolume(int volume)
{
	// 0 ～ 255 までに収める
	bgmVolume_ = std::clamp(volume, 0, 255);

	// 別のBGMが再生中
	if (currentBgm_ != static_cast<SoundID>(-1))
	{
		// IDからサウンドハンドルを抽出
		auto it = handles_.find(currentBgm_);

		// サウンドが読み込まれているか？
		if (it != handles_.end())
		{
			// 実音量を計算
			int volume = static_cast<int>(bgmVolume_ * (masterVolume_ / 255.0f));

			// 音量を変更
			ChangeVolumeSoundMem(volume, it->second);
		}
	}
}

void SoundManager::SetSeVolume(int volume)
{
	// 0 ～ 255 までに収める
	seVolume_ = std::clamp(volume, 0, 255);

	// 複製済みのループSEハンドルにも即時反映
	const int calcVol = static_cast<int>(seVolume_ * (masterVolume_ / 255.0f));
	for (int dupHandle : duplicatedHandles_)
	{
		if (dupHandle != -1 && CheckSoundMem(dupHandle) != -1)
		{
			ChangeVolumeSoundMem(calcVol, dupHandle);
		}
	}
}

void SoundManager::SetMasterVolume(int volume)
{
	// 0 ～ 255 までに収める
	masterVolume_ = std::clamp(volume, 0, 255);

	// 再生中のBGMに即時反映
	if (currentBgm_ != static_cast<SoundID>(-1))
	{
		// IDからサウンドハンドルを抽出
		auto it = handles_.find(currentBgm_);

		// サウンドが読み込まれているか？
		if (it != handles_.end())
		{
			// 実音量を計算
			int volume = static_cast<int>(bgmVolume_ * (masterVolume_ / 255.0f));

			// 音量を変更
			ChangeVolumeSoundMem(volume, it->second);
		}
	}
}

void SoundManager::AddBgmVolume(int delta)
{
	SetBgmVolume(bgmVolume_ + delta);
}

void SoundManager::AddSeVolume(int delta)
{
	SetSeVolume(seVolume_ + delta);
}

void SoundManager::AddMasterVolume(int delta)
{
	SetMasterVolume(masterVolume_ + delta);
}

void SoundManager::PlayLoopSE(SoundID id)
{
	auto it = handles_.find(id);
	if (it == handles_.end())
		return;

	int volume = static_cast<int>(seVolume_ * (masterVolume_ / 255.0f));
	ChangeVolumeSoundMem(volume, it->second);

	// すでに再生中なら最初からやり直さない
	if (CheckSoundMem(it->second) == 1)
		return;
}

void SoundManager::StopLoopSE(SoundID id)
{
	auto it = handles_.find(id);
	if (it == handles_.end())
		return;

	if (CheckSoundMem(it->second) != 0)
	{
		StopSoundMem(it->second);
	}
}

bool SoundManager::IsPlayingSE(SoundID id) const
{
	auto it = handles_.find(id);
	if (it == handles_.end())
		return false;

	return CheckSoundMem(it->second) == 1;
}

int SoundManager::CreateLoopSEHandle(SoundID id)
{
	auto it = handles_.find(id);
	if (it == handles_.end() || it->second == -1)
	{
		return -1;
	}

	int dupHandle = DuplicateSoundMem(it->second);
	if (dupHandle != -1)
	{
		duplicatedHandles_.push_back(dupHandle);
	}
	return dupHandle;
}

void SoundManager::PlayLoopSEHandle(int handle, float volumeScale)
{
	if (handle == -1) return;

	const int playState = CheckSoundMem(handle);
	if (playState == -1) return; // 無効ハンドルなら再生しない

	float clampedScale = std::clamp(volumeScale, 0.0f, 1.0f);
	int volume = static_cast<int>(seVolume_ * (masterVolume_ / 255.0f) * clampedScale);
	ChangeVolumeSoundMem(volume, handle);

	if (playState == 1)
	{
		return;
	}

	PlaySoundMem(handle, DX_PLAYTYPE_LOOP, true);
}

void SoundManager::StopLoopSEHandle(int handle)
{
	if (handle == -1) return;

	if (CheckSoundMem(handle) != 0)
	{
		StopSoundMem(handle);
	}
}

void SoundManager::DeleteSEHandle(int& handle)
{
	if (handle == -1) return;

	StopSoundMem(handle);
	DeleteSoundMem(handle);

	auto it = std::find(duplicatedHandles_.begin(), duplicatedHandles_.end(), handle);
	if (it != duplicatedHandles_.end())
	{
		duplicatedHandles_.erase(it);
	}
	handle = -1;
}