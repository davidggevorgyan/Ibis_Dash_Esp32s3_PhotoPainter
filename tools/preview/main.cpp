// Draws every layout with sample data into <out dir>/<id>.ppm and cases/<id>-<case>.ppm.
#include <string>

#include "canvas.h"
#include "dashboard.h"
#include "layout_logic.h"
#include "samples.h"

int main(int argc, char **argv) {
  if (argc != 2) return 1;
  const std::string out = argv[1];
  static Canvas canvas;
  for (const Case &c : cases()) {
    for (const LayoutInfo &layout : LAYOUTS) {
      dashboardDraw(canvas, c.data, layout.id);
      canvas.save(c.suffix.empty() ? out + "/" + layout.id + ".ppm" : out + "/cases/" + layout.id + "-" + c.suffix + ".ppm");
    }
  }
}
