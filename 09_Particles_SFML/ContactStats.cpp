#include "ContactStats.h"

#include <algorithm>
#include <atomic>
#include <cstdio>

namespace
{
	/* Un indice de shard par thread */
	atomic<size_t> nextShard{ 0 };
	thread_local const size_t shardIndex = nextShard.fetch_add(1, memory_order_relaxed);
}

ContactStats::ContactStats(const float _radius)
	: radius(_radius)
{
}

void ContactStats::Record(const float _overlap)
{
	Shard& _shard = shards[shardIndex % ShardCount];
	++_shard.contacts;
	_shard.worstOverlap = max(_shard.worstOverlap, _overlap);
	const int _bucket = min(static_cast<int>(_overlap / radius * 8.0f), static_cast<int>(_shard.histogram.size()) - 1);
	++_shard.histogram[_bucket];
}

void ContactStats::Reset()
{
	for (Shard& _shard : shards)
	{
		_shard.contacts = 0;
		_shard.worstOverlap = 0.0f;
		_shard.histogram.fill(0);
	}
}

string ContactStats::GetLine() const
{
	int64_t _contacts = 0;
	float _worstOverlap = 0.0f;
	array<int64_t, 8> _histogram{};
	for (const Shard& _shard : shards)
	{
		_contacts += _shard.contacts;
		_worstOverlap = max(_worstOverlap, _shard.worstOverlap);
		for (size_t _bucket = 0; _bucket < _histogram.size(); ++_bucket)
		{
			_histogram[_bucket] += _shard.histogram[_bucket];
		}
	}

	const int64_t _deep = _histogram[4] + _histogram[5] + _histogram[6] + _histogram[7];
	const double _deepPercent = _contacts > 0 ? 100.0 * _deep / _contacts : 0.0;
	char _buffer[160];
	snprintf(_buffer, sizeof(_buffer), "Contacts/frame : %lld   pire chevauchement : %.2f px   profonds : %.1f %%",
		static_cast<long long>(_contacts), _worstOverlap, _deepPercent);
	return _buffer;
}
