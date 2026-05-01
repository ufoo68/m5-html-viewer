#pragma once

#include <Arduino.h>
#include <M5GFX.h>

struct M5HtmlViewerTheme {
  uint16_t background = TFT_BLACK;
  uint16_t text = TFT_WHITE;
  uint16_t muted = TFT_DARKGREY;
  uint16_t heading = TFT_WHITE;
  uint16_t link = TFT_CYAN;
  uint16_t rule = TFT_DARKGREY;
};

struct M5HtmlViewerStyle {
  uint8_t textSize = 1;
  uint16_t color = TFT_WHITE;
  bool bold = false;
  bool italic = false;
  bool link = false;
};

class M5HtmlViewer {
public:
  explicit M5HtmlViewer(M5GFX& display);

  void setViewport(int16_t x, int16_t y, int16_t width, int16_t height);
  void setTheme(const M5HtmlViewerTheme& theme);
  void setPadding(uint8_t padding);
  void setBaseTextSize(uint8_t size);
  void setLineGap(uint8_t gap);
  void setScrollY(int16_t scrollY);

  int16_t contentHeight() const;

  void render(const char* html);
  void render(const String& html);

private:
  static constexpr uint8_t kStyleStackDepth = 8;

  M5GFX* _display;
  M5HtmlViewerTheme _theme;
  M5HtmlViewerStyle _style;
  M5HtmlViewerStyle _styleStack[kStyleStackDepth];
  uint8_t _styleDepth = 0;

  int16_t _x = 0;
  int16_t _y = 0;
  int16_t _w = 0;
  int16_t _h = 0;
  uint8_t _padding = 4;
  uint8_t _baseTextSize = 1;
  uint8_t _lineGap = 3;
  int16_t _scrollY = 0;
  int16_t _cursorX = 0;
  int16_t _cursorY = 0;
  int16_t _lineHeight = 8;
  int16_t _lineIndent = 0;
  int16_t _contentHeight = 0;
  bool _lineHasContent = false;
  bool _lastWasSpace = false;

  void resetLayout();
  void pushStyle();
  void popStyle();
  void applyTag(const String& rawTag);
  void openTag(String tag, const String& rawTag);
  void closeTag(String tag);
  void drawTextRun(const String& text);
  void drawWord(const String& word);
  void drawSpace();
  void newLine(uint8_t extraGap = 0);
  void ensureLineHeight();
  void drawHorizontalRule();
  void drawBullet();
  bool visibleY(int16_t y, int16_t height) const;
  int16_t viewportLeft() const;
  int16_t viewportRight() const;
  int16_t viewportTop() const;
  int16_t viewportBottom() const;
  String normalizeTagName(const String& tag) const;
  String decodeEntity(const String& entity) const;
};
