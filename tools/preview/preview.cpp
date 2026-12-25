// Draws every network-mode screen to a BMP, three times life size.
//   tools/preview/build.sh   ->   tools/preview/out/*.png
#include <Adafruit_GFX.h>
#include "../../src/net.h"

static void save(GFXcanvas16 &g, const char *dir, const char *name) {
  const int S = 3, W = g.width() * S, H = g.height() * S, row = (W * 3 + 3) & ~3;
  char path[512];
  snprintf(path, sizeof path, "%s/%s.bmp", dir, name);
  FILE *f = fopen(path, "wb");
  if (!f) { perror(path); exit(1); }
  uint8_t hd[54] = {'B', 'M'};
  uint32_t size = 54 + row * H, off = 54, ih = 40, w = W, h = H, planes_bpp = 1 | (24 << 16);
  memcpy(hd + 2, &size, 4); memcpy(hd + 10, &off, 4); memcpy(hd + 14, &ih, 4);
  memcpy(hd + 18, &w, 4); memcpy(hd + 22, &h, 4); memcpy(hd + 26, &planes_bpp, 4);
  fwrite(hd, 1, 54, f);
  uint8_t *line = (uint8_t *)calloc(row, 1);
  for (int y = H - 1; y >= 0; y--) {
    for (int x = 0; x < W; x++) {
      uint16_t p = g.getPixel(x / S, y / S);
      line[x * 3 + 2] = (p >> 11) * 255 / 31;
      line[x * 3 + 1] = ((p >> 5) & 63) * 255 / 63;
      line[x * 3 + 0] = (p & 31) * 255 / 31;
    }
    fwrite(line, 1, row, f);
  }
  fclose(f);
}

int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : ".";
  GFXcanvas16 g(240, 135);
  struct { const char *name; bool a; bool ready; NetRead r; } shots[] = {
      {"ready_b", false, true, {N_NONE, N_NONE}},
      {"orange_b", false, false, {N_ORANGE, N_NONE}},
      {"green_b", false, false, {N_GREEN, N_NONE}},
      {"blue_b", false, false, {N_BLUE, N_NONE}},
      {"brown_b", false, false, {N_BROWN, N_NONE}},
      {"orange_or_brown_b", false, false, {N_ORANGE, N_BROWN}},
      {"white_b", false, false, {N_WHITE, N_NONE}},
      {"none_b", false, false, {N_NONE, N_NONE}},
      {"green_a", true, false, {N_GREEN, N_NONE}},
  };
  // one sheet of everything, twice life size, three across
  const int n = sizeof(shots) / sizeof(shots[0]), cols = 3, gap = 6;
  GFXcanvas16 sheet(cols * (240 + gap) + gap, ((n + cols - 1) / cols) * (135 + gap) + gap);
  sheet.fillScreen(net565(70, 70, 70));
  int k = 0;
  for (auto &s : shots) {
    netDraw(g, s.a, s.ready ? nullptr : &s.r);
    save(g, dir, s.name);
    sheet.drawRGBBitmap(gap + (k % cols) * (240 + gap), gap + (k / cols) * (135 + gap), g.getBuffer(), 240, 135);
    k++;
  }
  save(sheet, dir, "sheet");
  return 0;
}
