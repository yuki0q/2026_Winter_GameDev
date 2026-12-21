#pragma once

#include "SoundTable.h"

class SoundManager
{
public:
	// シングルトン（生成・取得・削除）
	static void CreateInstance(void) { if (instance_ == nullptr) { instance_ = new SoundManager(); } }
	static SoundManager* GetInstance(void) { return instance_; }
	static void DeleteInstance(void) { if (instance_ != nullptr) { delete instance_; instance_ = nullptr; } }

private:
	// 静的インスタンス
	static SoundManager* instance_;

	SoundManager();		// コンストラクタ
	~SoundManager();	// デストラクタ

	// コピー・ムーブ操作を禁止
	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;
	SoundManager(SoundManager&&) = delete;
	SoundManager& operator=(SoundManager&&) = delete;

public:
	// 初期化
	void Init(void);

	// サウンド制御
	// 指定したシーンのサウンドテーブルを読み込む
	void LoadSceneSound(LoadScene scene);

	// 指定したシーンのサウンドテーブルを削除する
	void DeleteSceneSound(LoadScene scene);

	void PlayBGM(SoundID id);		// BGMを再生
	void StopBGM(void);				// BGMを止める
	void PlaySE(SoundID id);		// SEを再生
	void DeleteAll(void);			// 全てのサウンド削除

	// 音量設定
	void SetBgmVolume(int volume);		// 0～255
	void SetSeVolume(int volume);		// 0～255
	void SetMasterVolume(int volume);	// 0～255

	// 相対変更（メニュー操作用）
	void AddBgmVolume(int delta);
	void AddSeVolume(int delta);
	void AddMasterVolume(int delta);

	int GetBgmVolume(void) const { return bgmVolume_; }
	int GetSeVolume(void) const { return seVolume_; }
	int GetMasterVolume(void) const { return masterVolume_; }

	void PlayLoopSE(SoundID id);	// ループSEを再生（再生中なら維持）
	void StopLoopSE(SoundID id);	// 指定したループSEを停止
	bool IsPlayingSE(SoundID id) const;	// 再生中か確認

	// 個別ループSE用（DuplicateSoundMem で複製したハンドルを返す。失敗時は -1）
	int CreateLoopSEHandle(SoundID id);
	void PlayLoopSEHandle(int handle, float volumeScale = 1.0f);
	void StopLoopSEHandle(int handle);
	void DeleteSEHandle(int& handle);

private:
	std::unordered_map<SoundID, int> handles_;	// ハンドル管理用
	std::vector<int> duplicatedHandles_;		// 複製ハンドル管理用（一括解放用）

	// 現在再生されているBGM
	SoundID currentBgm_;

	int bgmVolume_;		// bgm音量
	int seVolume_;		// se音量
	int masterVolume_;	// master音量
};
