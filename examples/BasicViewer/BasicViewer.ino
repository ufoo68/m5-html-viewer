#include <M5Unified.h>
#include <M5HtmlViewer.h>

M5HtmlViewer viewer(M5.Display);
int16_t scrollY = 0;

const char* html = R"HTML(
<h1>M5 HTML Viewer</h1>
<p>This is a lightweight HTML subset rendering test for Arduino.</p>
<hr>
<h2>Supported tags</h2>
<ul>
  <li><b>Headings</b> and paragraphs</li>
  <li><a href="https://m5stack.com">Links</a> with underline</li>
  <li>Line breaks<br>and horizontal rules</li>
</ul>
<p><small>Images, CSS, and JavaScript are intentionally out of scope for now.</small></p>
)HTML";

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);

  viewer.setViewport(0, 0, M5.Display.width(), M5.Display.height());
  viewer.setPadding(8);
  viewer.render(html);
}

void loop() {
  M5.update();
  bool changed = false;
  if (M5.BtnA.wasPressed()) {
    scrollY -= 20;
    if (scrollY < 0) {
      scrollY = 0;
    }
    changed = true;
  }
  if (M5.BtnC.wasPressed()) {
    scrollY += 20;
    if (scrollY > viewer.contentHeight()) {
      scrollY = viewer.contentHeight();
    }
    changed = true;
  }
  if (changed) {
    viewer.setScrollY(scrollY);
    viewer.render(html);
  }
}
