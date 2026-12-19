#pragma once
#include "hud.hpp"
namespace wheel::atlas {
constexpr Pixel gold = 0xffffbd52, mint = 0xff68e5c1, white = 0xfff5edd9,
                ink = 0xff14232c;
inline Pixel routeColor(char type) {
  switch (type) {
  case 'g':
    return 0xffcf976c;
  case 't':
    return 0xffa46e53;
  case 'h':
    return 0xffffc769;
  case 'w':
    return 0xff559cae;
  default:
    return 0xffe3e2cc;
  }
}
struct Chart {
  Frame &f;
  int left, top, w, h;
  double x, z, scale;
  int column(double east) const {
    return left + w / 2 + int(std::round((east - z) * scale));
  }
  int row(double south) const {
    return top + h / 2 + int(std::round((south - x) * scale));
  }
  void dot(int u, int v, Pixel color, int size = 0) {
    for (int y = std::max(top, v - size); y <= std::min(top + h - 1, v + size);
         y++)
      for (int x = std::max(left, u - size);
           x <= std::min(left + w - 1, u + size); x++)
        f.rgb[y * Frame::w + x] = color;
  }
  void line(double x1, double z1, double x2, double z2, Pixel color,
            int size = 0) {
    int a = column(z1), b = row(x1), c = column(z2), d = row(x2);
    if (std::max(a, c) < left || std::min(a, c) >= left + w ||
        std::max(b, d) < top || std::min(b, d) >= top + h)
      return;
    int steps = std::max({1, std::abs(c - a), std::abs(d - b)});
    for (int i = 0; i <= steps; i++)
      dot(a + (c - a) * i / steps, b + (d - b) * i / steps, color, size);
  }
  void draw(const County &world, const Car &car, const Route &route,
            bool full) {
    for (int j = top; j < top + h; j++)
      for (int i = left; i < left + w; i++) {
        double south = x + (j - top - h / 2) / scale,
               east = z + (i - left - w / 2) / scale;
        int region = district(south, east);
        auto base = ground[region - 1];
        Pixel color = 0xff000000u | ((base & 0xfcfcfcu) >> 2);
        if (water(south, east))
          color = 0xff195271;
        if (full && ((i - left) % 80 == 0 || (j - top) % 64 == 0))
          color = 0xff526353;
        f.rgb[j * Frame::w + i] = color;
      }
    for (auto e : links) {
      auto a = nodes[e.a], b = nodes[e.b];
      line(a.x, a.z, b.x, b.z, routeColor(e.type));
    }
    auto p = project(car.x, car.z, links[world.link]);
    if (County::grass(car, world.link))
      line(car.x, car.z, p.x, p.z, gold);
    int id = route.toward(world.link, p.t);
    line(p.x, p.z, nodes[id].x, nodes[id].z, mint, 1);
    for (int step = 0; step < count && id != route.target; step++) {
      int k = route.next[id];
      if (k < 0)
        break;
      auto e = links[k];
      auto a = nodes[e.a], b = nodes[e.b];
      line(a.x, a.z, b.x, b.z, mint, 1);
      id = id == e.a ? e.b : e.a;
    }
    for (int i = 0; i < places; i++) {
      int u = column(nodes[i].z), v = row(nodes[i].x);
      if (i == route.target)
        dot(u, v, gold, 4);
      dot(u, v, ink, 2);
      dot(u, v, i == route.target ? gold : white, 1);
    }
    int u = column(car.z), v = row(car.x);
    dot(u, v, ink, 3);
    dot(u, v, mint, 2);
    for (int i = 3; i < 8; i++)
      dot(u + int(i * std::cos(car.yaw)), v + int(i * std::sin(car.yaw)),
          white);
  }
};
inline Chart sheet(Frame &f) {
  return {f, 10, 34, 320, 192, 4800 - 4960, 8000 - 4760, .02};
}
inline int pick(Frame &f, int x, int y, int current) {
  auto map = sheet(f);
  if (x >= 338 && y >= 76 && y < 166)
    return current / 5 * 5 + (y - 76) / 18;
  int best = current, dist = 144;
  for (int i = 0; i < places; i++) {
    int dx = map.column(nodes[i].z) - x, dy = map.row(nodes[i].x) - y;
    if (dx * dx + dy * dy < dist) {
      dist = dx * dx + dy * dy;
      best = i;
    }
  }
  return best;
}
inline std::string place(int id) {
  return std::string(nodes[id].id) + " " + nodes[id].name;
}
inline void overview(Frame &f, const County &world, const Car &car) {
  std::fill(f.rgb.begin(), f.rgb.end(), ink);
  auto label = [&](int u, int v, std::string_view line, Pixel color = white) {
    printText(f, u, v, line, color);
  };
  int sel = world.selection, region = sel / 5;
  Route route;
  route.set(sel);
  sheet(f).draw(world, car, route, true);
  for (int i = 0; i < 12; i++) {
    int d = districts[i];
    label(13 + 80 * (i % 4), 37 + 64 * (i / 4),
          (d < 10 ? "0" : "") + std::to_string(d),
          d == region + 1 ? gold : white);
  }
  label(10, 8, "SAINT ALDER   /   COUNTY ATLAS", gold);
  label(10, 20, "16 KM X 9.6 KM     NORTH UP     12 DISTRICTS     60 PLACES");
  label(341, 39, "< DISTRICT " + std::to_string(region + 1) + " / 12 >", mint);
  label(341, 53, names[region], gold);
  for (int j = 0; j < 5; j++) {
    int id = region * 5 + j;
    if (id == sel)
      for (int y = 76 + j * 18; y < 92 + j * 18; y++)
        std::fill_n(f.rgb.begin() + y * Frame::w + 338, 140, 0xff334952);
    label(341, 80 + j * 18, place(id), id == sel ? gold : white);
  }
  label(341, 177,
        std::to_string(int(route.remaining(car, world.link))) + " M BY ROAD",
        mint);
  label(341, 194, "ENTER  SET ROUTE");
  label(341, 207, "F      FAST TRAVEL");
  label(341, 220, "F2     CLOSE");
  label(10, 234, "PAVED");
  label(53, 234, "HIGHWAY", routeColor('h'));
  label(109, 234, "GRAVEL", routeColor('g'));
  label(161, 234, "TRAIL", routeColor('t'));
  label(205, 234, "ICE CLOSED", routeColor('w'));
  label(284, 234, "ROUTE", mint);
  label(
      10, 252,
      "CLICK A PLACE OR USE ARROWS     LEFT/RIGHT DISTRICT     UP/DOWN PLACE");
}
inline void navigator(Frame &f, const County &world, const Car &car,
                      const Mail &mail) {
  Chart local{f, 378, 171, 94, 91, car.x, car.z, .235};
  local.draw(world, car, world.route, false);
  for (int y = 218; y < 262; y++)
    std::fill_n(f.rgb.begin() + y * Frame::w + 10, 320, ink);
  int region = district(car.x, car.z);
  auto type = links[world.link].type;
  std::string surface = County::grass(car, world.link) ? "GRASS"
                        : type == 't'                  ? "TRAIL"
                        : type == 'g'                  ? "GRAVEL"
                        : type == 'h'                  ? "HIGHWAY"
                                                       : "PAVED";
  printText(f, 16, 223,
            std::string(names[region - 1]) + "   /   " + surface + "   " +
                std::to_string(int(std::abs(car.speed) * 3.6)) + " KM/H",
            white);
  auto dist = int(world.route.remaining(car, world.link));
  printText(f, 16, 236,
            place(world.route.target) + "   " + std::to_string(dist) + " M" +
                (world.tour ? "  / TOUR" : ""),
            mint);
  int objective = mailTarget(mail);
  bool close = distance(car.x, car.z, objective) < 18;
  std::string msg =
      mail.cash()
          ? "MAIL COMPLETE   150 USD"
          : std::string(
                close ? (car.speed == 0
                             ? (mail.active() ? "E DELIVER" : "M LOAD PARCELS")
                             : "SPACE STOP")
                      : "MAIL") +
                "   /   " + place(objective);
  printText(f, 16, 249, msg, gold);
}
} // namespace wheel::atlas
