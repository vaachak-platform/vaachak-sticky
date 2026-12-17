#pragma once
// Some catalogs answer a book's download link with a small HTML page instead
// of the file. Standard Ebooks sends visitors without an account a "Your
// download has started" page whose <meta http-equiv="refresh"> carries a
// one-time download token; a browser follows it, and so does Get Books.

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace OpdsMetaRefresh {

// The URL in the first meta-refresh tag of html, with &amp; decoded, or "".
inline std::string findUrl(const std::string_view html) {
  std::string lower(html);
  std::transform(lower.begin(), lower.end(), lower.begin(),
                 [](const unsigned char c) { return static_cast<char>(std::tolower(c)); });
  size_t from = 0;
  while (true) {
    const size_t start = lower.find("<meta", from);
    if (start == std::string::npos) return {};
    const size_t end = lower.find('>', start);
    if (end == std::string::npos) return {};
    from = end;
    const std::string_view tag = std::string_view(lower).substr(start, end - start);
    if (tag.find("http-equiv") == std::string_view::npos || tag.find("refresh") == std::string_view::npos) continue;
    const size_t u = tag.find("url=");
    if (u == std::string_view::npos) continue;
    size_t pos = start + u + 4;
    while (pos < end && (html[pos] == '\'' || html[pos] == '"' || html[pos] == ' ')) ++pos;
    size_t stop = pos;
    while (stop < end && html[stop] != '"' && html[stop] != '\'' &&
           !std::isspace(static_cast<unsigned char>(html[stop])))
      ++stop;
    std::string url(html.substr(pos, stop - pos));
    for (size_t amp = url.find("&amp;"); amp != std::string::npos; amp = url.find("&amp;", amp + 1))
      url.erase(amp + 1, 4);
    return url;
  }
}

}  // namespace OpdsMetaRefresh
