#include "GitaActivity.h"

#include "vaachak/common/SdText.h"

void GitaActivity::onEnter() {
  Activity::onEnter();
  quotes = gita::parse(vaachak::readLines(gita::kQuotesPath));
  if (quotes.empty()) quotes = gita::builtin();
  int y = 0, m = 0, d = 0;
  vaachak::localDate(y, m, d);
  index = gita::pick(vaachak::dayOfYear(y, m, d), static_cast<int>(quotes.size()));
  requestUpdate();
}

void GitaActivity::step(const int delta) {
  const int n = static_cast<int>(quotes.size());
  if (n == 0) return;
  index = ((index + delta) % n + n) % n;
  requestUpdate();
}

void GitaActivity::loop() {
  if (vaachak::backRequested(mappedInput, renderer)) {
    finish();
    return;
  }
  int x = 0, y = 0;
  if (mappedInput.wasScreenTapped(x, y)) {
    if (prevBox.contains(x, y)) step(-1);
    if (nextBox.contains(x, y)) step(1);
    return;
  }
  using B = MappedInputManager::Button;
  if (mappedInput.wasReleased(B::Left) || mappedInput.wasReleased(B::Up) || mappedInput.wasReleased(B::PageBack)) {
    step(-1);
  } else if (mappedInput.wasReleased(B::Right) || mappedInput.wasReleased(B::Down) ||
             mappedInput.wasReleased(B::PageForward) || mappedInput.wasReleased(B::Confirm)) {
    step(1);
  }
}

void GitaActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const auto area = vaachak::drawChrome(renderer, mappedInput, tr(STR_VK_GITA_QUOTE));
  const auto& b = area.body;
  const int buttonH = 56;
  const int gap = 12;
  const int textBottom = b.bottom() - buttonH - 2 * gap;

  if (!quotes.empty()) {
    const auto& q = quotes[index];
    const int font = UI_12_FONT_ID;
    const int lh = renderer.getLineHeight(font);
    const int maxLines = (textBottom - b.y - 3 * lh) / lh;
    const auto lines = renderer.wrappedText(font, q.text.c_str(), b.w - 24, maxLines > 1 ? maxLines : 1);
    const int blockH = static_cast<int>(lines.size()) * lh + 2 * lh;
    int y = b.y + (textBottom - b.y - blockH) / 2;
    if (y < b.y) y = b.y;
    for (const auto& line : lines) {
      vaachak::centeredIn(renderer, font, vaachak::Box{b.x, y, b.w, lh}, line.c_str());
      y += lh;
    }
    y += lh;
    vaachak::centeredIn(renderer, UI_10_FONT_ID, vaachak::Box{b.x, y, b.w, lh}, q.reference.c_str(), true,
                        EpdFontFamily::BOLD);
  }

  const int half = (b.w - gap) / 2;
  prevBox = vaachak::Box{b.x, b.bottom() - buttonH, half, buttonH};
  nextBox = vaachak::Box{b.x + half + gap, b.bottom() - buttonH, half, buttonH};
  vaachak::button(renderer, prevBox, tr(STR_VK_PREVIOUS), false);
  vaachak::button(renderer, nextBox, tr(STR_VK_NEXT), false);

  vaachak::drawHints(renderer, mappedInput, tr(STR_VK_NEXT), tr(STR_VK_PREVIOUS), tr(STR_VK_NEXT));
  renderer.displayBuffer();
}
