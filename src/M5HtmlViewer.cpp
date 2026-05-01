#include "M5HtmlViewer.h"

M5HtmlViewer::M5HtmlViewer(M5GFX& display) : _display(&display) {
  _w = display.width();
  _h = display.height();
  _style.color = _theme.text;
}

void M5HtmlViewer::setViewport(int16_t x, int16_t y, int16_t width, int16_t height) {
  _x = x;
  _y = y;
  _w = width;
  _h = height;
}

void M5HtmlViewer::setTheme(const M5HtmlViewerTheme& theme) {
  _theme = theme;
  _style.color = theme.text;
}

void M5HtmlViewer::setPadding(uint8_t padding) {
  _padding = padding;
}

void M5HtmlViewer::setBaseTextSize(uint8_t size) {
  _baseTextSize = size < 1 ? 1 : size;
}

void M5HtmlViewer::setLineGap(uint8_t gap) {
  _lineGap = gap;
}

void M5HtmlViewer::setScrollY(int16_t scrollY) {
  _scrollY = scrollY < 0 ? 0 : scrollY;
}

int16_t M5HtmlViewer::contentHeight() const {
  return _contentHeight;
}

void M5HtmlViewer::render(const String& html) {
  render(html.c_str());
}

void M5HtmlViewer::render(const char* html) {
  if (html == nullptr || _display == nullptr) {
    return;
  }

  resetLayout();
  _display->fillRect(_x, _y, _w, _h, _theme.background);
  _display->setTextDatum(lgfx::textdatum_t::top_left);

  String text;
  String tag;
  bool inTag = false;

  for (const char* p = html; *p; ++p) {
    const char c = *p;
    if (c == '<') {
      if (text.length() > 0) {
        drawTextRun(text);
        text = "";
      }
      inTag = true;
      tag = "";
      continue;
    }
    if (c == '>' && inTag) {
      applyTag(tag);
      inTag = false;
      continue;
    }
    if (inTag) {
      tag += c;
    } else {
      text += c;
    }
  }

  if (text.length() > 0) {
    drawTextRun(text);
  }
  const int16_t finalHeight = _cursorY + _lineHeight - viewportTop() + _scrollY;
  if (finalHeight > _contentHeight) {
    _contentHeight = finalHeight;
  }
}

void M5HtmlViewer::resetLayout() {
  _style = M5HtmlViewerStyle();
  _style.textSize = _baseTextSize;
  _style.color = _theme.text;
  _styleDepth = 0;
  _cursorX = viewportLeft();
  _cursorY = viewportTop() - _scrollY;
  _lineIndent = 0;
  _lineHasContent = false;
  _lastWasSpace = false;
  ensureLineHeight();
  _contentHeight = 0;
}

void M5HtmlViewer::pushStyle() {
  if (_styleDepth < kStyleStackDepth) {
    _styleStack[_styleDepth++] = _style;
  }
}

void M5HtmlViewer::popStyle() {
  if (_styleDepth > 0) {
    _style = _styleStack[--_styleDepth];
  } else {
    _style = M5HtmlViewerStyle();
    _style.textSize = _baseTextSize;
    _style.color = _theme.text;
  }
}

void M5HtmlViewer::applyTag(const String& rawTag) {
  String tag = rawTag;
  tag.trim();
  if (tag.length() == 0 || tag[0] == '!') {
    return;
  }

  const bool closing = tag[0] == '/';
  if (closing) {
    tag.remove(0, 1);
    closeTag(normalizeTagName(tag));
    return;
  }

  const bool selfClosing = tag.endsWith("/");
  if (selfClosing) {
    tag.remove(tag.length() - 1);
  }
  openTag(normalizeTagName(tag), rawTag);
  if (selfClosing) {
    closeTag(normalizeTagName(tag));
  }
}

void M5HtmlViewer::openTag(String tag, const String&) {
  if (tag == "br") {
    newLine();
    return;
  }
  if (tag == "hr") {
    drawHorizontalRule();
    return;
  }
  if (tag == "p" || tag == "div" || tag == "section" || tag == "article") {
    if (_lineHasContent) {
      newLine(_lineGap);
    }
    return;
  }
  if (tag == "ul" || tag == "ol") {
    if (_lineHasContent) {
      newLine(_lineGap);
    }
    return;
  }
  if (tag == "li") {
    if (_lineHasContent) {
      newLine();
    }
    _lineIndent = 12;
    drawBullet();
    return;
  }

  pushStyle();
  if (tag == "h1") {
    if (_lineHasContent) newLine(_lineGap);
    _style.textSize = _baseTextSize + 2;
    _style.color = _theme.heading;
    _style.bold = true;
  } else if (tag == "h2") {
    if (_lineHasContent) newLine(_lineGap);
    _style.textSize = _baseTextSize + 1;
    _style.color = _theme.heading;
    _style.bold = true;
  } else if (tag == "h3") {
    if (_lineHasContent) newLine(_lineGap);
    _style.textSize = _baseTextSize + 1;
    _style.color = _theme.heading;
  } else if (tag == "b" || tag == "strong") {
    _style.bold = true;
  } else if (tag == "i" || tag == "em") {
    _style.italic = true;
  } else if (tag == "a") {
    _style.link = true;
    _style.color = _theme.link;
  } else if (tag == "small") {
    if (_style.textSize > 1) {
      _style.textSize -= 1;
    }
    _style.color = _theme.muted;
  } else {
    popStyle();
  }
  ensureLineHeight();
}

void M5HtmlViewer::closeTag(String tag) {
  if (tag == "p" || tag == "div" || tag == "section" || tag == "article") {
    if (_lineHasContent) newLine(_lineGap);
    return;
  }
  if (tag == "li") {
    if (_lineHasContent) newLine();
    _lineIndent = 0;
    _cursorX = viewportLeft();
    return;
  }
  if (tag == "ul" || tag == "ol") {
    if (_lineHasContent) newLine(_lineGap);
    _lineIndent = 0;
    _cursorX = viewportLeft();
    return;
  }
  if (tag == "h1" || tag == "h2" || tag == "h3" || tag == "b" || tag == "strong" ||
      tag == "i" || tag == "em" || tag == "a" || tag == "small") {
    if (tag == "h1" || tag == "h2" || tag == "h3") {
      newLine(_lineGap + 1);
    }
    popStyle();
    ensureLineHeight();
  }
}

void M5HtmlViewer::drawTextRun(const String& text) {
  String word;
  for (uint16_t i = 0; i < text.length(); ++i) {
    const char c = text[i];
    if (c == '&') {
      int end = text.indexOf(';', i + 1);
      if (end > 0 && end - static_cast<int>(i) <= 8) {
        word += decodeEntity(text.substring(i + 1, end));
        i = end;
        continue;
      }
    }
    if (c == '\r') {
      continue;
    }
    if (c == '\n' || c == '\t' || c == ' ') {
      if (word.length() > 0) {
        drawWord(word);
        word = "";
      }
      drawSpace();
    } else {
      word += c;
    }
  }
  if (word.length() > 0) {
    drawWord(word);
  }
}

void M5HtmlViewer::drawWord(const String& word) {
  ensureLineHeight();
  _display->setTextSize(_style.textSize);
  const int16_t wordWidth = _display->textWidth(word);
  if (_lineHasContent && _cursorX + wordWidth > viewportRight()) {
    newLine();
  }

  if (visibleY(_cursorY, _lineHeight)) {
    _display->setTextColor(_style.color, _theme.background);
    _display->drawString(word, _cursorX, _cursorY);
    if (_style.bold) {
      _display->drawString(word, _cursorX + 1, _cursorY);
    }
    if (_style.link) {
      const int16_t underlineY = _cursorY + _lineHeight - 1;
      _display->drawLine(_cursorX, underlineY, _cursorX + wordWidth, underlineY, _style.color);
    }
  }

  _cursorX += wordWidth;
  _lineHasContent = true;
  _lastWasSpace = false;
  const int16_t height = _cursorY + _lineHeight - viewportTop() + _scrollY;
  if (height > _contentHeight) {
    _contentHeight = height;
  }
}

void M5HtmlViewer::drawSpace() {
  if (!_lineHasContent || _lastWasSpace) {
    return;
  }
  _display->setTextSize(_style.textSize);
  const int16_t spaceWidth = _display->textWidth(" ");
  if (_cursorX + spaceWidth > viewportRight()) {
    newLine();
    return;
  }
  _cursorX += spaceWidth;
  _lastWasSpace = true;
}

void M5HtmlViewer::newLine(uint8_t extraGap) {
  _cursorX = viewportLeft() + _lineIndent;
  _cursorY += _lineHeight + _lineGap + extraGap;
  _lineHasContent = false;
  _lastWasSpace = false;
  const int16_t height = _cursorY - viewportTop() + _scrollY;
  if (height > _contentHeight) {
    _contentHeight = height;
  }
}

void M5HtmlViewer::ensureLineHeight() {
  _display->setTextSize(_style.textSize);
  const int16_t defaultHeight = 8 * _style.textSize;
  const int16_t fontHeight = _display->fontHeight();
  _lineHeight = defaultHeight > fontHeight ? defaultHeight : fontHeight;
}

void M5HtmlViewer::drawHorizontalRule() {
  if (_lineHasContent) {
    newLine(_lineGap);
  }
  const int16_t y = _cursorY + (_lineHeight / 2);
  if (visibleY(y, 1)) {
    _display->drawLine(viewportLeft(), y, viewportRight(), y, _theme.rule);
  }
  newLine(_lineGap);
}

void M5HtmlViewer::drawBullet() {
  ensureLineHeight();
  const int16_t bulletX = viewportLeft() + 3;
  const int16_t bulletY = _cursorY + (_lineHeight / 2);
  if (visibleY(_cursorY, _lineHeight)) {
    _display->fillCircle(bulletX, bulletY, 2, _theme.text);
  }
  _cursorX = viewportLeft() + _lineIndent;
  _lineHasContent = true;
  _lastWasSpace = false;
}

bool M5HtmlViewer::visibleY(int16_t y, int16_t height) const {
  return y + height >= _y && y <= viewportBottom();
}

int16_t M5HtmlViewer::viewportLeft() const {
  return _x + _padding;
}

int16_t M5HtmlViewer::viewportRight() const {
  return _x + _w - _padding - 1;
}

int16_t M5HtmlViewer::viewportTop() const {
  return _y + _padding;
}

int16_t M5HtmlViewer::viewportBottom() const {
  return _y + _h - _padding - 1;
}

String M5HtmlViewer::normalizeTagName(const String& tag) const {
  String name = tag;
  name.trim();
  const int space = name.indexOf(' ');
  if (space >= 0) {
    name = name.substring(0, space);
  }
  name.toLowerCase();
  return name;
}

String M5HtmlViewer::decodeEntity(const String& entity) const {
  if (entity == "amp") return "&";
  if (entity == "lt") return "<";
  if (entity == "gt") return ">";
  if (entity == "quot") return "\"";
  if (entity == "apos") return "'";
  if (entity == "nbsp") return " ";
  return "&" + entity + ";";
}
