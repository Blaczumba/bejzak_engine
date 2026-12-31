#include "lib/file/file.h"

#include <cstddef>
#include <format>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace lib::file {
namespace {

constexpr std::string_view SEPARATOR = "/";

// Calls the function with the consecutive pieces which make up the joined path.
template <typename Function>
void forEachPiece(std::span<const std::string_view> paths, Function&& function) {
  std::string_view previous;
  for (std::string_view path : paths) {
    if (path.empty()) {
      continue;
    }
    std::string_view piece = path;
    if (!previous.empty()) {
      const bool endsWithSeparator = previous.ends_with(SEPARATOR);
      const bool startsWithSeparator = path.starts_with(SEPARATOR);
      if (endsWithSeparator && startsWithSeparator) {
        piece.remove_prefix(SEPARATOR.size());
      } else if (!endsWithSeparator && !startsWithSeparator) {
        function(SEPARATOR);
      }
    }
    function(piece);
    previous = path;
  }
}

size_t getJoinedSize(std::span<const std::string_view> paths) {
  size_t size = 0;
  forEachPiece(paths, [&size](std::string_view piece) {
    size += piece.size();
  });
  return size;
}

void writeJoined(std::span<const std::string_view> paths, char* destination) {
  forEachPiece(paths, [&destination](std::string_view piece) {
    destination += piece.copy(destination, piece.size());
  });
}

}  // namespace

std::string_view getExtension(std::string_view path) {
  // Dots in the names of the directories do not start the extension.
  const size_t position = path.find_last_of("./");
  if (position == std::string_view::npos || path[position] != '.') [[unlikely]] {
    throw std::runtime_error(std::format("File {} does not contain an extension.", path));
  }
  return path.substr(position);
}

std::string joinPaths(std::span<const std::string_view> paths) {
  std::string result;
  result.resize_and_overwrite(getJoinedSize(paths), [paths](char* data, size_t size) {
    writeJoined(paths, data);
    return size;
  });
  return result;
}

size_t joinPathsInto(std::span<char> buffer, std::span<const std::string_view> paths) {
  const size_t size = getJoinedSize(paths);
  if (size >= buffer.size()) [[unlikely]] {
    throw std::length_error(
        std::format("Joined path of {} characters does not fit in the buffer of size {}.", size,
                    buffer.size()));
  }
  writeJoined(paths, buffer.data());
  buffer[size] = '\0';
  return size;
}

}  // namespace lib::file
