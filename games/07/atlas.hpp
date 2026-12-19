#pragma once
#include "mail.hpp"
#include <limits>
namespace wheel::atlas {
struct Node {
  double x, z;
  const char *id, *name;
};
struct Link {
  int a, b;
  char type;
};
} // namespace wheel::atlas
#include "atlas_data.hpp"

namespace wheel::atlas {
constexpr int places = 60, count = std::size(nodes),
              segments = std::size(links);
inline int district(double x, double z) {
  return districts[std::clamp(int((4960 + x) / 3200), 0, 2) * 4 +
                   std::clamp(int((4760 + z) / 4000), 0, 3)];
}
// Local atlas sheets use 40 metres per unit.
inline bool water(double x, double z) {
  int d = district(x, z);
  if (d != 10 && d != 2 && d != 5)
    return false;
  double u = std::fmod((z + 4760) / 40, 100.),
         v = std::fmod((x + 4960) / 40, 80.);
  auto oval = [&](double a, double b, double rx, double ry) {
    double dx = (u - a) / rx, dy = (v - b) / ry;
    return dx * dx + dy * dy < 1;
  };
  if (d == 10)
    return oval(50, 36, 24, 16) && !oval(56, 30, 3, 2);
  if (d == 2)
    return v >= 66 || (u >= 87 && v >= 36);
  return oval(9, 21, 6, 3) || oval(32, 43, 6, 3) || oval(82, 57, 6, 3) ||
         oval(39, 69, 6, 3) || oval(68, 16, 6, 3) || oval(59, 54, 6, 3);
}
inline double distance(double x, double z, int id) {
  return std::hypot(x - nodes[id].x, z - nodes[id].z);
}
inline double length(Link e) {
  return distance(nodes[e.a].x, nodes[e.a].z, e.b);
}
inline double width(char type) {
  return type == 'h' ? 8 : type == 't' ? 3.4 : type == 'g' ? 4.6 : 5.6;
}
inline bool connects(Link a, Link b) {
  return a.a == b.a || a.a == b.b || a.b == b.a || a.b == b.b;
}
struct Projection {
  double x, z, t, d;
};
inline Projection project(double x, double z, Link e) {
  auto a = nodes[e.a], b = nodes[e.b];
  double dx = b.x - a.x, dz = b.z - a.z;
  double t = std::clamp(((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz),
                        0., 1.);
  double u = a.x + dx * t, v = a.z + dz * t;
  return {u, v, t, std::hypot(u - x, v - z)};
}
// A link crossing on a sheet is not a junction. Change segments only at
// their shared endpoint, including unnamed bends and district gates.
inline int nearest(double x, double z, int from = -1) {
  int best = -1;
  double score = 1e20;
  for (int i = 0; i < segments; i++) {
    auto e = links[i];
    if (e.type == 'w')
      continue;
    if (from >= 0 && i != from) {
      auto current = links[from];
      if (!connects(current, e))
        continue;
      int shared = e.a == current.a || e.a == current.b ? e.a : e.b;
      if (distance(x, z, shared) > 24)
        continue;
    }
    double d = project(x, z, e).d;
    if (d < score) {
      score = d;
      best = i;
    }
  }
  return best;
}
struct Route {
  int target = -1;
  std::array<double, count> cost{};
  std::array<int, count> next{};
  void set(int id) {
    if (id == target)
      return;
    target = id;
    next.fill(-1);
    cost.fill(1e20);
    cost[id] = 0;
    std::array<bool, count> done{};
    for (int k = 0; k < count; k++) {
      int u = -1;
      for (int i = 0; i < count; i++)
        if (!done[i] && (u < 0 || cost[i] < cost[u]))
          u = i;
      if (u < 0 || cost[u] >= 1e20)
        break;
      done[u] = true;
      for (int i = 0; i < segments; i++) {
        auto e = links[i];
        if (e.type == 'w' || (u != e.a && u != e.b))
          continue;
        int v = u == e.a ? e.b : e.a;
        double alt = cost[u] + length(e);
        if (alt < cost[v]) {
          cost[v] = alt;
          next[v] = i;
        }
      }
    }
  }
  int toward(int link, double t) const {
    auto e = links[link];
    double len = length(e);
    return cost[e.a] + len * t < cost[e.b] + len * (1 - t) ? e.a : e.b;
  }
  double remaining(const Car &c, int link) const {
    auto p = project(c.x, c.z, links[link]);
    int to = toward(link, p.t);
    return p.d + cost[to] + distance(p.x, p.z, to);
  }
};
inline int mailTarget(const Mail &m) {
  return m.active() ? m.delivered + 2 : m.cash() ? 0 : 1;
}
struct County {
  Route route;
  int link = 0, selection = 1;
  bool chart = false, tour = false;
  County() {
    route.set(1);
    link = nearest(0, 0);
  }
  void place(Car &c, int id) {
    auto build = c.handling.build;
    c = Car::start(Mode::county);
    c.handling.build = build;
    c.x = nodes[id].x;
    c.z = nodes[id].z;
    link = nearest(c.x, c.z);
    tour = false;
    auto e = links[link];
    auto to = nodes[e.a == id ? e.b : e.a];
    c.yaw = std::atan2(to.x - c.x, to.z - c.z);
    if (id == 0) {
      c.z = 1;
      c.yaw = std::numbers::pi / 2;
    }
  }
  bool handoff(Mail &mail, const Car &c, bool pickup) {
    if (c.mode != Mode::county || c.speed != 0 || mail.cash() ||
        pickup != (!mail.active()) ||
        distance(c.x, c.z, mailTarget(mail)) >= 18)
      return false;
    ++mail.delivered;
    aim(mailTarget(mail));
    return true;
  }
  void aim(int id) {
    selection = id;
    route.set(id);
  }
  // Guided preview follows a route by arc length. Manual driving uses the
  // regular tyre and drivetrain simulation.
  void guide(Car &c) {
    auto p = project(c.x, c.z, links[link]);
    int to = route.toward(link, p.t);
    double d = distance(p.x, p.z, to);
    if (d < .01 && p.d <= .01) {
      if (to == route.target) {
        tour = false;
        c.stopImpact();
        return;
      }
      link = route.next[to];
      auto e = links[link];
      to = e.a == to ? e.b : e.a;
      d = length(e);
    }
    // Join from a shoulder without teleporting to the centreline.
    double tx = p.d > .01 ? p.x : nodes[to].x;
    double tz = p.d > .01 ? p.z : nodes[to].z;
    d = std::hypot(tx - c.x, tz - c.z);
    c.speed = std::max(0., c.speed);
    double wanted = std::min(c.handling.spec().top, std::sqrt(1 + 6 * d));
    c.speed += std::clamp(wanted - c.speed, -7. / hz, 4. / hz);
    double step = std::min(d, c.speed / hz);
    double dx = (tx - c.x) / d, dz = (tz - c.z) / d;
    c.x += dx * step;
    c.z += dz * step;
    c.yaw = std::atan2(dx, dz);
    c.handling.drive(c.speed);
    for (int i = 0; i < 4; i++) {
      c.handling.omega[i] = c.speed / c.handling.spec().radius;
      c.handling.spin[i] =
          std::remainder(c.handling.spin[i] + step / c.handling.spec().radius,
                         2 * std::numbers::pi);
    }
    if (p.d <= .01 && d - step < .01 && to == route.target) {
      tour = false;
      c.stopImpact();
    }
  }
  static bool yard(const Car &c) {
    return std::abs(c.z) < 9 && c.x >= -6 && c.x < 15;
  }
  static bool grass(const Car &c, int segment) {
    auto e = links[segment];
    return !yard(c) && project(c.x, c.z, e).d > width(e.type) + 2;
  }
  static bool blocked(const Car &c, int segment) {
    if (c.x < -4960 || c.x >= 4640 || c.z < -4760 || c.z >= 11240)
      return true;
    // Match the centres of the 22 m water tiles. Road decks stay passable.
    return grass(c, segment) &&
           water(22 * std::round(c.x / 22), 22 * std::round(c.z / 22));
  }
  void drive(Car &c, Road &road, Input in) {
    road.shutter = std::clamp(
        road.shutter + (c.x > 1 && std::abs(c.z - 1) < 6 ? 2.5 : -1.) / hz, 0.,
        1.);
    char type = links[link].type;
    c.surface = grass(c, link)                 ? Surface::grass
                : (type == 'g' || type == 't') ? Surface::gravel
                                               : Surface::pavement;
    if (tour) {
      guide(c);
      return;
    }
    auto old = c;
    c.step(in);
    int candidate = nearest(c.x, c.z, link);
    // Once clear of the shoulder a shortcut can rejoin any open road.
    if (grass(c, candidate))
      candidate = nearest(c.x, c.z);
    bool impact = blocked(c, candidate);
    if (std::abs(c.z) < 10 && std::abs(c.x) < 20) {
      auto h = c.footprint();
      for (auto wall : workshopWalls)
        impact |= h.hits(wall);
      impact |= (road.shutter < .75 && h.hits(door)) || h.hits(bollard(-1)) ||
                h.hits(bollard(1));
    }
    if (impact) {
      c = old;
      c.stopImpact();
      return;
    }
    link = candidate;
  }
};
} // namespace wheel::atlas
