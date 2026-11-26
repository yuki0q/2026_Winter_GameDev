#pragma once
#include <DxLib.h>
#include <string>
#include <vector>
#include <unordered_map>

struct WaypointEdge
{
	std::string toId;
	float costScale = 1.0f;
	bool enabled = true;
};

struct WaypointNode
{
	std::string id; // "floor01_01" などの文字列ID	
	VECTOR pos = { 0.0f, 0.0f, 0.0f };
	float hitRadius = 50.0f; // ノードの当たり判定半径
	bool isBlocked = false;  // 障害物・ギミック等で塞がれているか
	std::vector<WaypointEdge> edges;
};

class WaypointGraph
{
public:
	// ノードCSVとエッジCSVをそれぞれ読み込む
	bool LoadNodesCsv(const std::string& nodeCsvPath);
	bool LoadEdgesCsv(const std::string& edgeCsvPath);
	bool LoadFromCsv(const std::string& nodeCsvPath, const std::string& edgeCsvPath);

	void Clear(void);

	// 特定ノードと座標（または球・円中心）の当たり判定（3D球判定 / 水平XZ円判定）
	bool IsHitNodeSphere(const std::string& nodeId, const VECTOR& pos, float radius = 0.0f) const;
	bool IsHitNodeCircleXZ(const std::string& nodeId, const VECTOR& pos, float radius = 0.0f) const;

	// いずれかのノードと接触しているかチェック（ヒットしたノードIDを返す。無ければ空文字 ""）
	std::string FindHitNodeIdSphere(const VECTOR& pos, float radius = 0.0f) const;
	std::string FindHitNodeIdCircleXZ(const VECTOR& pos, float radius = 0.0f) const;

	// ノードの通行可否
	void SetNodeBlocked(const std::string& nodeId, bool blocked);
	bool IsNodeBlocked(const std::string& nodeId) const;

	// 経路探索（startPos から goalPos までの経路座標列）
	bool FindPath(const VECTOR& startPos, const VECTOR& goalPos, std::vector<VECTOR>& outPath) const;

	// デバッグ描画（ノードの当たり判定範囲とエッジ接続線）
	void DrawDebug(bool drawXZCircle = true) const;

	const std::unordered_map<std::string, WaypointNode>& GetNodes(void) const { return nodes_; }

private:
	std::unordered_map<std::string, WaypointNode> nodes_;

	// 通行可能なノードの中から最も近いノードIDを取得
	std::string FindNearestReachableNodeId(const VECTOR& pos) const;

	// A* でノードID列を探索
	bool FindNodePathAStar(const std::string& startId, const std::string& goalId, std::vector<std::string>& outNodeIds) const;
};

