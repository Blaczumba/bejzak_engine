#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>

namespace lib::file {

// Returns the extension including the dot, as a view of the given path. Throws if there is none.
std::string_view getExtension(std::string_view path);

template <typename T>
concept PathLike = std::convertible_to<const T&, std::string_view>;

// Joins the paths with exactly one separator between each two of them, no matter if they already
// end or start with it. Empty paths are skipped. Allocates at most once.
std::string joinPaths(std::span<const std::string_view> paths);

template <PathLike... Paths>
std::string joinPaths(const Paths&... paths) {
  return joinPaths(std::array<std::string_view, sizeof...(Paths)>{paths...});
}

// Same as joinPaths(), but writes the null-terminated result to the buffer instead of allocating.
// Returns the size of the result without the null terminator. Throws if the buffer is too small.
size_t joinPathsInto(std::span<char> buffer, std::span<const std::string_view> paths);

template <PathLike... Paths>
size_t joinPathsInto(std::span<char> buffer, const Paths&... paths) {
  return joinPathsInto(buffer, std::array<std::string_view, sizeof...(Paths)>{paths...});
}

}  // namespace lib::file
