#include "WaypointGraph.h"
#include "CsvLoader.h"
#include <queue>
#include <algorithm>
#include <cmath>
#include <cfloat>

void WaypointGraph::Clear(void)
{
	nodes_.clear();
}

bool WaypointGraph::LoadNodesCsv(const std::string& nodeCsvPath)
{
	nodes_.clear();

	const auto rows = CsvLoader::Load(nodeCsvPath, false);
	if (rows.empty())
	{
		return false;
	}

	for (const auto& row : rows)
	{
		// 最低でも id, x, y, z の4列が必要（5列目に radius を想定）
		if (row.size() < 4 || row[0].empty())
		{
			continue;
		}

		WaypointNode node;
		node.id = row[0];
		node.pos = VGet(
			CsvLoader::ToFloat(row[1], 0.0f),
			CsvLoader::ToFloat(row[2], 0.0f),
			CsvLoader::ToFloat(row[3], 0.0f)
		);
		node.hitRadius = (row.size() >= 5) ? CsvLoader::ToFloat(row[4], 50.0f) : 50.0f;
		if (node.hitRadius < 0.0f)
		{
			node.hitRadius = 0.0f;
		}
		node.isBlocked = false;

		nodes_[node.id] = std::move(node);
	}

	return !nodes_.empty();
}

bool WaypointGraph::LoadEdgesCsv(const std::string& edgeCsvPath)
{
	if (nodes_.empty())
	{
		return false;
	}

	for (auto& pair : nodes_)
	{
		pair.second.edges.clear();
	}

	const auto rows = CsvLoader::Load(edgeCsvPath, false);
	if (rows.empty())
	{
		return false;
	}

	for (const auto& row : rows)
	{
		// 最低でも from_id, to_id の2列が必要
		if (row.size() < 2 || row[0].empty() || row[1].empty())
		{
			continue;
		}

		const std::string& fromId = row[0];
		const std::string& toId = row[1];

		auto fromIt = nodes_.find(fromId);
		auto toIt = nodes_.find(toId);
		if (fromIt == nodes_.end() || toIt == nodes_.end())
		{
			continue;
		}

		WaypointEdge edge;
		edge.toId = toId;
		edge.costScale = (row.size() >= 3) ? CsvLoader::ToFloat(row[2], 1.0f) : 1.0f;
		if (edge.costScale <= 0.0f)
		{
			edge.costScale = 1.0f;
		}

		int enabledVal = (row.size() >= 4) ? CsvLoader::ToInt(row[3], 1) : 1;
		edge.enabled = (enabledVal != 0);

		fromIt->second.edges.push_back(edge);
	}

	return true;
}

bool WaypointGraph::LoadFromCsv(const std::string& nodeCsvPath, const std::string& edgeCsvPath)
{
	if (!LoadNodesCsv(nodeCsvPath))
	{
		return false;
	}
	return LoadEdgesCsv(edgeCsvPath);
}

bool WaypointGraph::IsHitNodeSphere(const std::string& nodeId, const VECTOR& pos, float radius) const
{
	auto it = nodes_.find(nodeId);
	if (it == nodes_.end())
	{
		return false;
	}

	const WaypointNode& node = it->second;
	float combinedR = node.hitRadius + radius;
	float dx = pos.x - node.pos.x;
	float dy = pos.y - node.pos.y;
	float dz = pos.z - node.pos.z;
	float distSq = dx * dx + dy * dy + dz * dz;

	return distSq <= (combinedR * combinedR);
}

bool WaypointGraph::IsHitNodeCircleXZ(const std::string& nodeId, const VECTOR& pos, float radius) const
{
	auto it = nodes_.find(nodeId);
	if (it == nodes_.end())
	{
		return false;
	}

	const WaypointNode& node = it->second;
	float combinedR = node.hitRadius + radius;
	float dx = pos.x - node.pos.x;
	float dz = pos.z - node.pos.z;
	float distSq = dx * dx + dz * dz;

	return distSq <= (combinedR * combinedR);
}

std::string WaypointGraph::FindHitNodeIdSphere(const VECTOR& pos, float radius) const
{
	for (const auto& pair : nodes_)
	{
		if (IsHitNodeSphere(pair.first, pos, radius))
		{
			return pair.first;
		}
	}
	return "";
}

std::string WaypointGraph::FindHitNodeIdCircleXZ(const VECTOR& pos, float radius) const
{
	for (const auto& pair : nodes_)
	{
		if (IsHitNodeCircleXZ(pair.first, pos, radius))
		{
			return pair.first;
		}
	}
	return "";
}

void WaypointGraph::SetNodeBlocked(const std::string& nodeId, bool blocked)
{
	auto it = nodes_.find(nodeId);
	if (it != nodes_.end())
	{
		it->second.isBlocked = blocked;
	}
}

bool WaypointGraph::IsNodeBlocked(const std::string& nodeId) const
{
	auto it = nodes_.find(nodeId);
	if (it == nodes_.end())
	{
		return true;
	}
	return it->second.isBlocked;
}

std::string WaypointGraph::FindNearestReachableNodeId(const VECTOR& pos) const
{
	std::string bestId;
	float bestDistSq = FLT_MAX;

	for (const auto& pair : nodes_)
	{
		const WaypointNode& node = pair.second;
		if (node.isBlocked)
		{
			continue;
		}

		float dx = node.pos.x - pos.x;
		float dz = node.pos.z - pos.z;
		float distSq = dx * dx + dz * dz;

		if (distSq < bestDistSq)
		{
			bestDistSq = distSq;
			bestId = node.id;
		}
	}

	return bestId;
}

bool WaypointGraph::FindNodePathAStar(
	const std::string& startId,
	const std::string& goalId,
	std::vector<std::string>& outNodeIds) const
{
	outNodeIds.clear();

	auto startIt = nodes_.find(startId);
	auto goalIt = nodes_.find(goalId);
	if (startIt == nodes_.end() || goalIt == nodes_.end())
	{
		return false;
	}
	if (startIt->second.isBlocked || goalIt->second.isBlocked)
	{
		return false;
	}

	if (startId == goalId)
	{
		outNodeIds.push_back(goalId);
		return true;
	}

	struct QueueItem
	{
		std::string id;
		float fScore;
		bool operator>(const QueueItem& other) const { return fScore > other.fScore; }
	};

	auto distXZ = [&](const std::string& aId, const std::string& bId) -> float {
		const VECTOR& a = nodes_.at(aId).pos;
		const VECTOR& b = nodes_.at(bId).pos;
		float dx = b.x - a.x;
		float dz = b.z - a.z;
		return std::sqrt(dx * dx + dz * dz);
		};

	std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> openSet;
	std::unordered_map<std::string, std::string> cameFrom;
	std::unordered_map<std::string, float> gScore;

	for (const auto& pair : nodes_)
	{
		gScore[pair.first] = FLT_MAX;
	}

	gScore[startId] = 0.0f;
	openSet.push({ startId, distXZ(startId, goalId) });

	while (!openSet.empty())
	{
		std::string current = openSet.top().id;
		openSet.pop();

		if (current == goalId)
		{
			std::string cur = goalId;
			while (true)
			{
				outNodeIds.push_back(cur);
				if (cur == startId)
				{
					break;
				}
				auto it = cameFrom.find(cur);
				if (it == cameFrom.end())
				{
					outNodeIds.clear();
					return false;
				}
				cur = it->second;
			}
			std::reverse(outNodeIds.begin(), outNodeIds.end());
			return true;
		}

		const WaypointNode& currentNode = nodes_.at(current);
		for (const auto& edge : currentNode.edges)
		{
			if (!edge.enabled)
			{
				continue;
			}

			auto nextIt = nodes_.find(edge.toId);
			if (nextIt == nodes_.end() || nextIt->second.isBlocked)
			{
				continue;
			}

			float stepCost = distXZ(current, edge.toId) * edge.costScale;
			float tentativeG = gScore[current] + stepCost;

			if (tentativeG < gScore[edge.toId])
			{
				cameFrom[edge.toId] = current;
				gScore[edge.toId] = tentativeG;
				float f = tentativeG + distXZ(edge.toId, goalId);
				openSet.push({ edge.toId, f });
			}
		}
	}

	return false;
}

bool WaypointGraph::FindPath(const VECTOR& startPos, const VECTOR& goalPos, std::vector<VECTOR>& outPath) const
{
	outPath.clear();
	if (nodes_.empty())
	{
		return false;
	}

	std::string startId = FindNearestReachableNodeId(startPos);
	std::string goalId = FindNearestReachableNodeId(goalPos);
	if (startId.empty() || goalId.empty())
	{
		return false;
	}

	std::vector<std::string> nodeIds;
	if (!FindNodePathAStar(startId, goalId, nodeIds))
	{
		return false;
	}

	for (const std::string& id : nodeIds)
	{
		outPath.push_back(nodes_.at(id).pos);
	}

	outPath.push_back(goalPos);
	return true;
}

void WaypointGraph::DrawDebug(bool drawXZCircle) const
{
	const unsigned int textColor = GetColor(255, 255, 255);
	const unsigned int shadowColor = GetColor(0, 0, 0);

	for (const auto& pair : nodes_)
	{
		const WaypointNode& node = pair.second;
		unsigned int nodeColor = node.isBlocked ? GetColor(255, 60, 60) : GetColor(0, 220, 255);

		// エッジの描画
		for (const auto& edge : node.edges)
		{
			auto toIt = nodes_.find(edge.toId);
			if (toIt == nodes_.end())
			{
				continue;
			}
			unsigned int lineColor = (!edge.enabled || node.isBlocked || toIt->second.isBlocked)
				? GetColor(120, 120, 120)
				: GetColor(255, 220, 0);

			DrawLine3D(
				VAdd(node.pos, VGet(0.0f, 10.0f, 0.0f)),
				VAdd(toIt->second.pos, VGet(0.0f, 10.0f, 0.0f)),
				lineColor
			);
		}

		// ノード当たり判定の描画
		if (node.hitRadius > 0.0f)
		{
			if (drawXZCircle)
			{
				DrawSphere3D(
					VAdd(node.pos, VGet(0.0f, 5.0f, 0.0f)),
					node.hitRadius,
					24,
					nodeColor,
					nodeColor,
					FALSE
				);
			}
			else
			{
				DrawSphere3D(node.pos, node.hitRadius, 16, nodeColor, nodeColor, FALSE);
			}
		}

		// ノード名をノード位置（少し浮かせて）に描画
		if (!node.id.empty())
		{
			VECTOR labelWorldPos = VAdd(node.pos, VGet(0.0f, 30.0f, 0.0f)); // 地面や球と重なりにくい高さに調整
			VECTOR screenPos = ConvWorldPosToScreenPos(labelWorldPos);

			// カメラの視界内（0.0f <= z <= 1.0f）にある場合のみ描画
			if (screenPos.z >= 0.0f && screenPos.z <= 1.0f)
			{
				int x = static_cast<int>(screenPos.x);
				int y = static_cast<int>(screenPos.y);

				// 背景やステージ色と被っても読みやすいように1px影を敷く
				DrawString(x + 1, y + 1, node.id.c_str(), shadowColor);
				DrawString(x, y, node.id.c_str(), textColor);
			}
		}
	}
}