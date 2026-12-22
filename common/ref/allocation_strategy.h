#pragma once

#include <cstdint>
#include <expected>
#include <format>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "common/ref/reference_counter_with_metadata.h"
#include "common/util/engine_exception.h"

namespace common {

enum class AllocationPolicy : uint8_t {
  POOL_BASED
};

template <typename Resource, AllocationPolicy policy>
class AllocationStrategy {};

template <typename Resource>
class AllocationStrategy<Resource, AllocationPolicy::POOL_BASED> {
public:
  AllocationStrategy() {
    _counters.push_back(std::make_unique<ReferenceCounterWithMetadata<Resource>>());
  }

  ResourceRef<Resource> transferResource(
      Resource&& resource, const MetadataFor<Resource>& metadata) {
    std::expected<ResourceRef<Resource>, typename ReferenceCounterWithMetadata<Resource>::Error>
        expectedRef;
    for (std::unique_ptr<ReferenceCounterWithMetadata<Resource>>& counter : _counters) {
      // Fast path: a counter has a free spot.
      expectedRef = counter->transferResource(std::move(resource), metadata);
      if (expectedRef.has_value()) {
        break;
      }
    }

    if (!expectedRef.has_value()) [[unlikely]] {
      // Slow path: very rare, if no counter has a free spot then allocate a new one or take the
      // spare one.
      _counters.push_back(_counterToBeReclaimed.has_value() ?
                              std::move(*_counterToBeReclaimed) :
                              std::make_unique<ReferenceCounterWithMetadata<Resource>>());
      _counterToBeReclaimed.reset();
      expectedRef = _counters.back()->transferResource(std::move(resource), metadata);
      if (!expectedRef.has_value()) [[unlikely]] {
        throw EngineException(std::format("Failed to store the {}.", NAME_OF<Resource>));
      }
    }
    return std::move(*expectedRef);
  }

  void cleanEmptyCounters() {
    while (_counters.size() > 1 && _counters.back()->size() == 0) {
      if (!_counterToBeReclaimed.has_value()) {
        _counterToBeReclaimed = std::move(_counters.back());
      }
      _counters.pop_back();
    }
  }

private:
  std::vector<std::unique_ptr<ReferenceCounterWithMetadata<Resource>>> _counters;
  // TODO: Change to std::inplace_vector
  std::optional<std::unique_ptr<ReferenceCounterWithMetadata<Resource>>> _counterToBeReclaimed;
};

}  // namespace common
