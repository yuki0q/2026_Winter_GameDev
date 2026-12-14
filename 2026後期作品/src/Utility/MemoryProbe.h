#pragma once
#include <cstdio>
#include <Windows.h>
#include <Psapi.h>

#pragma comment(lib, "Psapi.lib")

// メモリ使用量の計測用（どこで増えているかを調べるための、デバッグ用の道具）
//
// 使い方：調べたい場所に MEM_LOG("名前"); を書く。出力ウィンドウに、
//   [Mem] 名前                     private=  312.4 MB (+45.2)  workingSet=  280.1 MB
// と、その時点のメモリ使用量と、前回の MEM_LOG からの増加量が出る。
//   private    : このプロセスが確保した量（タスクマネージャーの「コミットサイズ」に近い）
//   workingSet : 実際に物理メモリに載っている量（タスクマネージャーの「メモリ」に近い）
// ※ビデオメモリ（テクスチャなど）は含まれない。
// ※リリースビルドでは何もしない（MEM_LOG が消える）。
namespace MemoryProbe
{
	inline void Log(const char* label)
	{
		PROCESS_MEMORY_COUNTERS_EX pmc = {};
		if (!GetProcessMemoryInfo(GetCurrentProcess(),
			reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc)))
		{
			return;
		}

		static double prevPrivateMb = 0.0;

		const double privateMb = static_cast<double>(pmc.PrivateUsage) / (1024.0 * 1024.0);
		const double workingMb = static_cast<double>(pmc.WorkingSetSize) / (1024.0 * 1024.0);

		char text[256];
		std::snprintf(text, sizeof(text),
			"[Mem] %-34s private=%7.1f MB (%+6.1f)  workingSet=%7.1f MB\n",
			label, privateMb, privateMb - prevPrivateMb, workingMb);
		OutputDebugStringA(text);

		prevPrivateMb = privateMb;
	}
}

#ifdef _DEBUG
#define MEM_LOG(label) MemoryProbe::Log(label)
#else
#define MEM_LOG(label) ((void)0)
#endif
