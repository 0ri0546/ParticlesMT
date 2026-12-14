#pragma once

#include <array>
#include <cstdint>
#include <string>

using namespace std;

/*
* Statistiques de contact affichées dans le HUD : nombre de contacts, pire chevauchement, histogramme.
*
* Record() est lock-free et sans opération atomique : chaque thread écrit dans son propre
* accumulateur, donc aucun partage de cache-line entre les workers. Reset() et GetLine()
* agrègent les accumulateurs, à appeler quand plus aucun thread n'appelle Record().
*/
class ContactStats
{
public:
	explicit ContactStats(const float _radius);

	void Record(const float _overlap);
	void Reset();
	string GetLine() const;

private:
	static constexpr size_t ShardCount = 128;

	struct Shard
	{
		int64_t contacts = 0;
		float worstOverlap = 0.0f;
		array<int64_t, 8> histogram{}; // Chevauchement en huitièmes de rayon
	};

	float radius = 1.0f;
	array<Shard, ShardCount> shards{};
};
