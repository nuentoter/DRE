#include "atlas_ui.hpp"
#include "view.hpp"
#include <charconv>
#include <chrono>
#include <iostream>
#include <string>
#include <string_view>
#ifdef WHEEL_DISPLAY
#include <SDL.h>
#endif
using namespace wheel;
using Timer = std::chrono::steady_clock;
void require(bool condition, const char *message) {
  if (!condition)
    throw std::runtime_error(message);
}
// Record inputs once with no render work. Replay them through camera
// switches and check the full vehicle state after every tick.
void verifyMouse() {
  Road road(7);
  auto car = Car::start(Mode::county);
  for (int i = 0; i < 800; i++)
    road.drive(car, road.pilot(car));
  const auto original = car;
  Frame frame;
  for (auto camera : {Camera::chase, Camera::cockpit}) {
    Look look;
    frame.draw(car, &road, camera);
    auto initial = frame.rgb;
    auto depths = frame.depth;
    look.scroll(2);
    frame.draw(car, &road, camera, look);
    require(frame.rgb != initial, "zoom in");
    auto close = frame.rgb;
    look.scroll(-4);
    frame.draw(car, &road, camera, look);
    require(frame.rgb != initial && frame.rgb != close, "zoom out");
    look.scroll(2);
    look.move(camera, 230, -20);
    frame.draw(car, &road, camera, look);
    require(frame.rgb != initial, "mouse rotation");
    for (float side : {-1.f, 1.f})
      for (float pitch : {-1.f, 1.f})
        for (float zoom : {-1.f, 1.f}) {
          look = {};
          look.move(camera, side * 880, pitch * 10000);
          look.scroll(zoom * 100);
          require(look.zoom == zoom * 6 && std::abs(look.yaw) <= 3.142f,
                  "look limits");
          frame.draw(car, &road, camera, look);
          for (auto d : frame.depth)
            require(std::isfinite(d) && d >= .0399f, "look depth");
        }
    look = {};
    frame.draw(car, &road, camera, look);
    require(frame.rgb == initial && frame.depth == depths && car == original,
            "mouse reset");
  }
}
void verifyCameras() {
  verifyMouse();
  Road road(7);
  std::vector<Input> inputs;
  auto start = Car::start(Mode::county);
  auto control = start;
  while (control.result == Result::running && inputs.size() < 5000) {
    inputs.push_back(road.pilot(control));
    road.drive(control, inputs.back());
  }
  require(control.result == Result::finished, "camera route fixture");
  Frame f;
  Camera camera = Camera::chase;
  auto car = start;
  control = start;
  int turns = 0, crests = 0;
  auto check = [&] {
    f.draw(car, &road, camera);
    auto pixels = f.rgb;
    auto depths = f.depth;
    toggle(camera);
    f.draw(car, &road, camera);
    require(f.rgb != pixels, "view did not switch");
    for (auto d : f.depth)
      require(std::isfinite(d) && d >= .0399f, "near-plane depth");
    // Look through the lower windscreen, above the steering wheel. A road
    // surface must be present here even when the far lane drops out of sight.
    for (int j = 139; j <= 149; j++)
      for (int i = 222; i <= 258; i++) {
        auto k = j * Frame::w + i;
        require(f.depth[k] > 3 && f.depth[k] < 20, "obstructed windscreen");
      }
    toggle(camera);
    f.draw(car, &road, camera);
    require(pixels == f.rgb && depths == f.depth, "chase redraw mismatch");
  };
  for (auto input : inputs) {
    double previous = car.z;
    road.drive(control, input);
    road.drive(car, input);
    bool crest = road.at(previous).dy > 0 && road.at(car.z).dy <= 0;
    bool turn = input.turn && car.z > 30 && turns < 3;
    if (crest || turn) {
      check();
      crests += crest;
      turns += turn;
    }
    if (previous < 100 && car.z >= 100)
      toggle(camera);
    if (previous < 150 && car.z >= 150)
      toggle(camera);
    if (previous < 128 && car.z >= 128)
      f.draw(car, &road, camera);
    require(car == control, "camera changed simulation");
  }
  require(turns && crests && camera == Camera::chase,
          "turn or crest not exercised");
  // Cross a cone plane at close range using the original tape.
  car = Car::start(Mode::control);
  for (int i = 0; i < 443; i++) {
    car.step(tape(i));
    if (i >= 437)
      check();
  }
  std::cout << inputs.size() << " ticks, " << turns << " turns, " << crests
            << " crests\n";
}
void verifyStream() {
  Road full(7, Road::countyCount), stream = Road::county(7);
  auto car = Car::start(Mode::county), control = car;
  Frame a, b;
  int crossings = 0, frames = 0;
  auto compare = [&] {
    a.draw(car, &stream);
    b.draw(control, &full);
    require(a.rgb == b.rgb && a.depth == b.depth, "streamed geometry mismatch");
    int loads = stream.loads;
    a.draw(car, &stream);
    require(stream.loads == loads, "stationary cache churn");
    ++frames;
  };
  for (int leg = 0; leg < 2; leg++) {
    for (int tick = 0; tick < 10000 && car.result == Result::running; tick++) {
      int prev = car.passed;
      full.drive(control, full.pilot(control));
      stream.drive(car, stream.pilot(car));
      require(car == control, "streamed physics mismatch");
      if (prev != car.passed) {
        require(car.speed > 12, "slow boundary crossing");
        ++crossings;
        compare();
      }
      if (!leg && car.z >= 700)
        break;
    }
    if (!leg) {
      require(!stream.resident(0) && car.result == Result::running,
              "expected eviction");
      auto before = car;
      stream.turnAround(car);
      full.turnAround(control);
      require(car.speed == before.speed && car.x == before.x &&
                  car.z == before.z,
              "turn moved car");
      compare();
    }
  }
  require(crossings == 10 && car.result == Result::finished &&
              stream.resident(0),
          "failed reentry");
  require(stream.sector(0) == full.sector(0), "regenerated samples");
  // Approach the regenerated marker from a legal pose. A collision now
  // arrests motion and leaves the driver in control.
  car = Car::start(Mode::county);
  car.z = 64;
  car.x = full.at(car.z).x + 4.31;
  car.yaw = std::numbers::pi / 2;
  car.speed = 18;
  control = car;
  stream.drive(car, {});
  full.drive(control, {});
  require(car == control && car.result == Result::running && car.speed == 0 &&
              !stream.blocked(car.footprint()) &&
              std::abs(car.x - full.at(64).x - 4.41) < .001,
          "reentry marker stop");
  std::cout << "crossings=" << crossings << " matched_frames=" << frames
            << " peak=" << stream.loads - stream.evictions
            << " slot_bytes=" << stream.cache.size() * sizeof(Road::Slot)
            << " loads=" << stream.loads << " evictions=" << stream.evictions
            << "\n";
}
void showGarage(Frame &frame, const Car &car, Look look, bool parked,
                const Mail &mail = {}, bool countyMap = false) {
  auto model = car;
  model.x = model.z = model.yaw = 0;
  look.pitch = std::clamp(look.pitch, -.38f, .12f);
  look.zoom = std::clamp(look.zoom, -3.f, 3.f);
  frame.draw(model, nullptr, Camera::chase, look, true);
  hud(frame, car, parked, false, true, 0, true, mail, countyMap);
}
void verifyWorkshop(bool preview) {
  Frame f;
  for (unsigned i = 0; i < fleet.size(); i++) {
    auto road = Road::county(7);
    auto c = Car::start(Mode::county);
    c.handling.build.model = i;
    c.z = 1;
    c.yaw = std::numbers::pi / 2;
    bool opening = false, entered = false;
    for (int tick = 0; tick < 650; tick++) {
      road.animate(c);
      road.drive(c, {0, true});
      opening |= road.shutter > 0 && road.shutter < 1;
      require(!road.blocked(c.footprint()), "garage approach obstruction");
      if (preview && i == 0 && road.shutter == 1 && c.x < 3.6 && c.x >= 3.54) {
        f.draw(c, &road);
        f.save("approach.ppm");
      }
      if (Garage::enter(c)) {
        entered = true;
        break;
      }
    }
    require(opening && entered && c.speed == 0 && Garage::inBay(c) &&
                road.shutter == 1,
            "drive-in garage");
    require(!road.blocked(c.footprint()), "vehicle does not fit inside");
    showGarage(f, c, {1.12f, -.05f, 1}, false);
    if (preview && i == 4)
      f.save("workshop.ppm");
    Garage::leave(c);
    for (int t = 0; t < 130; t++)
      road.animate(c);
    require(road.shutter == 0 && !Garage::inside(c) &&
                !road.blocked(c.footprint()) && c.handling.build.model == i,
            "garage departure");
  }
}
void verifyTraffic(bool preview) {
  for (unsigned seed = 0; seed < 12; seed++) {
    auto road = Road::county(seed);
    auto c = Car::start(Mode::county);
    bool waited = false;
    for (int t = 0; t < 4000 && c.z < 130; t++) {
      road.animate(c);
      road.drive(c, road.pilot(c));
      require(!road.blocked(c.footprint()), "traffic overlap");
      if (road.traffic.occupiesRoad() && c.speed == 0) {
        require(c.z < 92, "late junction stop");
        if (preview && seed == 7 && !waited) {
          Frame f;
          f.draw(c, &road);
          f.save("junction.ppm");
        }
        waited = true;
      }
    }
    require(waited && c.z >= 130 && road.traffic.stalled,
            "blocked crossing did not clear");
    road.traffic = {};
    c.z = 96;
    c.x = road.at(96).x;
    c.speed = 0;
    for (int tick = 0; tick < 300; tick++)
      road.animate(c);
    require(!road.traffic.committed && road.traffic.offset > 10,
            "side traffic failed to yield");
    c.z = 113;
    for (int tick = 0; tick < 120; tick++)
      road.animate(c);
    require(road.traffic.committed && road.traffic.offset < 6,
            "driver did not resume");
  }
}
void verifyMail(bool preview) {
  for (unsigned model = 0; model < fleet.size(); model++)
    for (unsigned seed = 0; seed < 12; seed++)
      for (auto surface : {Surface::pavement, Surface::gravel}) {
        Road road = Road::county(seed);
        auto c = Car::start(Mode::county, surface);
        c.handling.build.model = model;
        Mail mail;
        require(!mail.interact(c), "pickup outside workshop");
        c.x = 10;
        c.z = 1;
        require(Garage::enter(c) && mail.interact(c) && !mail.interact(c),
                "pickup");
        Garage::leave(c);
        bool pictured = false;
        for (int tick = 0; tick < 18000 && mail.active(); tick++) {
          road.animate(c);
          road.drive(c, mail.tour(road, c));
          if (preview && model == 0 && seed == 7 &&
              surface == Surface::pavement && !pictured && c.z >= 144) {
            Frame f;
            f.draw(c, &road);
            hud(f, c, false, true, true, 0, false, mail);
            f.save("mail.ppm");
            pictured = true;
          }
          if (mail.ready(c)) {
            int before = mail.delivered;
            auto rolling = c;
            rolling.speed = .1;
            require(!mail.interact(rolling) && mail.interact(c) &&
                        !mail.interact(c),
                    "delivery gate");
            require(mail.delivered == before + 1 &&
                        mail.cash() == (before == 2 ? Mail::reward : 0),
                    "payment timing");
          }
        }
        require(mail.cash() == Mail::reward, "incomplete mail route");
      }
}
void verifyMailSave(bool resume) {
  MailFile ledger{"mail-test.sav"};
  Garage garage{"mail-car.sav"};
  auto mail = ledger.load();
  auto c = Car::start(Mode::county);
  auto road = Road::county(7);
  c.x = 10;
  c.z = 1;
  Garage::enter(c);
  if (!resume) {
    require(ledger.interact(mail, c) && garage.park(c, 7), "mail pickup save");
    Garage::leave(c);
    c.z = addresses[0].metre;
    require(ledger.interact(mail, c), "first stop save");
    return;
  }
  require(mail.delivered == 1 && mail.cash() == 0 && garage.load(c, road),
          "resume mail");
  require(!ledger.interact(mail, c) && garage.retrieve(),
          "reload duplicate pickup");
  Garage::leave(c);
  for (auto stop : addresses) {
    c.z = stop.metre;
    require(ledger.interact(mail, c) == (stop.metre != addresses[0].metre),
            "stop order");
  }
  mail = ledger.load();
  for (auto stop : addresses) {
    c.z = stop.metre;
    require(!ledger.interact(mail, c) && mail.cash() == Mail::reward,
            "duplicate payment");
  }
  c.x = 10;
  c.z = 1;
  Garage::enter(c);
  require(garage.park(c, 7) && garage.load(c, road) && garage.retrieve() &&
              !ledger.interact(mail, c) && ledger.load().cash() == Mail::reward,
          "garage reset earnings");
}
void verifyAtlas(bool preview) {
  using namespace wheel::atlas;
  static_assert(places == 60);
  Road road = Road::county(7);
  County world;
  auto c = Car::start(Mode::county);
  Frame f;
  Mail mail;
  for (unsigned model = 0; model < fleet.size(); ++model) {
    County field;
    auto driver = Car::start(Mode::county);
    driver.handling.build.model = model;
    driver.yaw = -std::numbers::pi / 2;
    for (int t = 0; t < 12 * hz && driver.x > -50; ++t)
      field.drive(driver, road, {0, true});
    require(driver.x <= -50 && driver.surface == Surface::grass,
            "leave shoulder onto grass");
    driver.stopImpact();
    driver.yaw = std::numbers::pi / 2;
    for (int t = 0; t < 12 * hz && driver.x < -1; ++t)
      field.drive(driver, road, {0, true});
    require(driver.x >= -1 && driver.surface == Surface::pavement,
            "return from grass");
  }
  // Cross a field onto a different road on the east side of Birch Falls.
  auto shortcut = Car::start(Mode::county);
  shortcut.x = -140;
  shortcut.z = 520;
  shortcut.yaw = std::numbers::pi / 2;
  County crossing;
  crossing.link = nearest(shortcut.x, shortcut.z);
  require(County::grass(shortcut, crossing.link), "shortcut starts on grass");
  for (int t = 0; t < 12 * hz && shortcut.x < -80; ++t)
    crossing.drive(shortcut, road, {0, true});
  require(shortcut.x >= -80 && shortcut.surface == Surface::pavement &&
              project(shortcut.x, shortcut.z, links[crossing.link]).d < 1,
          "acquire road after shortcut");
  shortcut.x = -3520;
  shortcut.z = 1240;
  require(County::blocked(shortcut, nearest(shortcut.x, shortcut.z)),
          "lake boundary");
  shortcut.x = -4961;
  require(County::blocked(shortcut, nearest(shortcut.x, shortcut.z)),
          "county boundary");
  int ice = 0;
  for (int i = 0; i < segments; i++) {
    auto e = links[i];
    if (e.type == 'w') {
      ++ice;
      continue;
    }
    auto a = nodes[e.a], b = nodes[e.b];
    for (int j = 0; j <= 20; j++) {
      double t = j * .05;
      require(project(std::lerp(a.x, b.x, t), std::lerp(a.z, b.z, t), e).d <
                  1e-7,
              "atlas centreline");
    }
  }
  require(ice > 0, "missing winter link");
  for (int i = 0; i < places; i++) {
    world.aim(i);
    for (int from = 0; from < 77; from++) {
      int v = from;
      for (int k = 0; k < count && v != i; k++) {
        int j = world.route.next[v];
        require(j >= 0 && links[j].type != 'w', "unreachable district");
        auto e = links[j];
        v = e.a == v ? e.b : e.a;
      }
      require(v == i, "route cycle");
    }
    world.place(c, i);
    require(district(c.x, c.z) == i / 5 + 1, "district lookup");
    require(pick(f, sheet(f).column(nodes[i].z), sheet(f).row(nodes[i].x), 0) ==
                i,
            "map selection");
    world.aim((i + 1) % places);
    f.draw(c, &road, Camera::chase, {}, false, &world);
    for (auto d : f.depth)
      require(std::isfinite(d) && d >= .0399f, "atlas render depth");
    navigator(f, world, c, mail);
    if (preview && i % 5 == 4)
      f.save("region-" + std::to_string(i / 5 + 1) + ".ppm");
  }
  world.place(c, 0);
  world.aim(1);
  if (preview) {
    world.selection = 9;
    overview(f, world, c);
    f.save("atlas.ppm");
    world.selection = 1;
    f.draw(c, &road, Camera::chase, {}, false, &world);
    hud(f, c, false, false, true, 0, false, mail, true);
    navigator(f, world, c, mail);
    f.save("start.ppm");
  }
  for (int tick = 0; tick < 500 && !Garage::inside(c); tick++)
    world.drive(c, road, {0, true});
  require(Garage::enter(c), "atlas garage");
  Garage::leave(c);
  world.link = nearest(c.x, c.z);
  for (int dest : {1, 2, 4, 3, 4, 0, 9, 49, 14, 0}) {
    world.aim(dest);
    world.tour = true;
    for (int t = 0; t < 250000 && world.tour; t++) {
      auto prev = c;
      world.drive(c, road, {});
      require(std::hypot(c.x - prev.x, c.z - prev.z) < .25, "atlas tour jump");
      if (preview && dest == 1 && t == 350) {
        f.draw(c, &road, Camera::chase, {}, false, &world);
        navigator(f, world, c, mail);
        f.save("drive.ppm");
      }
    }
    require(!world.tour && distance(c.x, c.z, dest) < .05 && c.speed == 0,
            "atlas tour arrival");
    if (dest == 4 && mail.delivered == 1)
      require(!world.handoff(mail, c, false), "early store");
    if (!mail.cash() && dest == mailTarget(mail))
      require(world.handoff(mail, c, dest == 1), "atlas handoff");
  }
  require(mail.cash() == Mail::reward && !world.handoff(mail, c, true),
          "county payment");
  std::cout << places << " places, 17 gates, " << segments << " segments, "
            << ice << " ice segments closed\n";
}

void verifyCollisions() {
  Road road = Road::county(7);
  for (unsigned model = 0; model < fleet.size(); model++) {
    for (int direction : {-1, 1}) {
      auto car = Car::start(Mode::county);
      car.handling.build.model = model;
      car.yaw = std::numbers::pi / 2;
      car.z = -16;
      car.x = direction * 2;
      car.speed = direction > 0 ? 24 : -6;
      auto extent =
          direction > 0 ? car.handling.spec().front : car.handling.spec().rear;
      for (int t = 0; t < 120 && car.speed != 0; t++)
        road.drive(car, {});
      require(car.speed == 0 && car.handling.stopped() &&
                  car.result == Result::running &&
                  !road.blocked(car.footprint()),
              "impact stop");
      require(std::abs(direction * car.x + extent - (markerOffset - .09)) <
                  .001,
              "bumper gap");
      auto x = car.x;
      for (int t = 0; t < 60; t++)
        road.drive(car,
                   direction > 0 ? Input{.down = true} : Input{.gas = true});
      require((car.x - x) * direction < -.01, "could not back away");
    }
  }
  auto car = Car::start(Mode::county);
  car.z = -12;
  car.x = 6.05;
  require(!road.blocked(car.footprint()), "clear shoulder between posts");
  car.x = 6.16;
  require(road.blocked(car.footprint()), "shoulder edge");
  car.yaw = std::numbers::pi / 2;
  car.z = 1.5;
  car.x = 5.03;
  require(road.blocked(car.footprint()), "garage shutter");
  car.x = 4.90;
  car.z = 4.1;
  require(road.blocked(car.footprint()), "garage bollard");
  car.handling.build.model = 4;
  car.z = -8;
  car.x = 3.6;
  require(!road.blocked(car.footprint()), "pickup nose overestimated");
  auto original = car;
  road.turnAround(car);
  require(car == original, "pickup tail turned into post");
  car = Car::start(Mode::county);
  car.z = Road::length;
  car.x = road.at(car.z).x + 5.6;
  require(road.blocked(car.footprint()), "sector marker");
  road.sector(5);
  require(road.blocked(car.footprint()), "evicted marker");
  auto cone = Car::start(Mode::slalom);
  cone.z = gates[0].z - halfLength - .2;
  cone.x = gates[0].x - opening;
  cone.speed = 16;
  double before = cone.z;
  cone.step({});
  require(cone.result == Result::missed && cone.z == before && cone.speed == 0,
          "cone penetration");
}
void verifyRoad() {
  Frame frame;
  for (unsigned seed = 0; seed < 200; seed++) {
    Road road(seed);
    std::array<Road::Sector, Road::count> reversed;
    for (int i = Road::count - 1; i >= 0; i--)
      reversed[i] = Road::generate(seed, i);
    for (int i = 0; i < Road::count; i++)
      require(reversed[i] == road.sector(i), "order-dependent road");
    for (int i = 1; i < Road::count; i++) {
      const auto &before = road.sector(i - 1), &after = road.sector(i);
      require(before.back() == after.front(), "open seam");
      auto &mid = before.back(), &lo = before[Road::steps - 1], &hi = after[1];
      require(std::abs((hi.x - lo.x) / (2 * Road::spacing) - mid.dx) < .03 &&
                  std::abs((hi.y - lo.y) / (2 * Road::spacing) - mid.dy) < .01,
              "seam tangent");
    }
    for (auto surface : {Surface::pavement, Surface::gravel}) {
      auto c = Car::start(Mode::county, surface);
      for (int tick = 0; tick < 5000 && c.result == Result::running; tick++) {
        auto prev = c;
        road.drive(c, road.pilot(c));
        if (prev.passed != c.passed) {
          require(c.passed == prev.passed + 1 &&
                      std::hypot(c.x - prev.x, c.z - prev.z) < .2 &&
                      std::abs(road.at(c.z).y - road.at(prev.z).y) < .04,
                  "boundary jump");
          if (seed == 7) {
            frame.draw(c, &road);
            auto pixels = frame.rgb;
            Road regenerated(seed);
            frame.draw(c, &regenerated);
            require(frame.rgb == pixels, "recreated view mismatch");
          }
        }
      }
      require(c.result == Result::finished && c.passed == Road::count,
              "unfinished route");
    }
  }
  Road a(7), b(8);
  require(a.sector(0) != b.sector(0), "ignored seed");
  auto c = Car::start(Mode::county);
  for (int i = 0; i < 500; i++)
    a.drive(c, {1, true});
  require(c.result == Result::running && c.speed == 0 &&
              !a.blocked(c.footprint()),
          "recoverable shoulder stop");
  a.drive(c, {0, false, false, true});
  require(c == Car::start(Mode::county), "road restart");
  std::cout << "200 seeds, 400 runs, 800 internal crossings verified\n";
}
void verifyGarage(bool parking) {
  Garage garage{"wheel-test.sav"};
  auto expected = Car::start(Mode::county, Surface::gravel);
  expected.handling.build = {4, true, true, true, true};
  expected.handling.build.finish = {2, 1, 2};
  expected.x = 11;
  expected.z = 1;
  expected.yaw = std::numbers::pi / 2;
  if (parking) {
    auto moving = expected;
    moving.speed = .01;
    require(!garage.park(moving, 42), "parked while moving");
    moving.speed = 0;
    moving.z = 7;
    require(!garage.park(moving, 42), "parked outside garage");
    require(garage.park(expected, 42) && !garage.park(expected, 7),
            "garage ownership");
  } else {
    auto restored = Car::start(Mode::county);
    auto road = Road::county(7);
    require(garage.load(restored, road) && road.seed == 42 &&
                restored == expected,
            "reload parked car");
    require(garage.retrieve() && !garage.retrieve() &&
                !garage.load(restored, road),
            "duplicate retrieval");
    restored.handling.build.finish.select(0);
    expected.handling.build.finish = {};
    require(restored == expected, "restoring paint changed mechanical state");
    Garage::leave(restored);
    road.drive(restored, {0, true});
    require(restored.speed > 0, "retrieved car cannot drive");
    std::ofstream(garage.file) << "WHEEL1 BF-001 7 0 0 0 0\n";
    require(garage.load(restored, road) && road.seed == 7 &&
                restored == Car::start(Mode::county) && garage.retrieve(),
            "legacy save");
    expected.x = -.375;
    expected.z = 2.125;
    expected.yaw = .1;
    std::ofstream(garage.file) << "WHEEL2 BF-005 1 1 1 1 42 1 -.375 2.125 .1\n";
    require(garage.load(restored, road) && restored == expected &&
                garage.retrieve(),
            "legacy build");
    std::ofstream(garage.file)
        << "WHEEL3 BF-005 1 1 1 1 99 1 2 42 1 -.375 2.125 .1\n";
    bool rejected = false;
    try {
      garage.load(restored, road);
    } catch (const std::runtime_error &) {
      rejected = true;
    }
    require(rejected && restored == expected, "invalid finish");
  }
}
void verifyFinish(bool preview) {
  auto road = Road::county(7);
  Frame f;
  for (unsigned i = 0; i < fleet.size(); i++) {
    auto car = Car::start(Mode::county);
    car.handling.build.model = i;
    car.handling.build.shortGears = true;
    auto stock = car;
    auto draw = [&] { f.draw(car, &road, Camera::chase, {1.18f, -.05f, 3}); };
    draw();
    auto original = f.rgb;
    auto &finish = car.handling.build.finish;
    for (int key : {1, 2, 3}) {
      finish.select(key);
      draw();
      require(f.rgb != original, "invisible appearance option");
      finish.select(0);
      draw();
      require(car == stock && f.rgb == original, "stock appearance mismatch");
    }
    finish = {i + 1, 1 + i % 2, 1 + i % 2};
    draw();
    if (preview)
      f.save("finish-" + std::to_string(i) + ".ppm");
    for (int t = 0; t < 600; t++) {
      Input in{t > 450 ? 1 : 0, true};
      road.drive(car, in);
      road.drive(stock, in);
    }
    finish.select(0);
    require(car == stock, "appearance changed simulation");
  }
}
void verifyFleet(bool previews) {
  Handling open, locked;
  locked.build.locked = true;
  require(locked.axle(0, 5, .5, 3) > open.axle(0, 5, .5, 3),
          "axle torque distribution");
  Frame frame;
  Road road;
  Input down{.down = true};
  for (unsigned i = 0; i < fleet.size(); i++) {
    auto c = Car::start(Mode::county, Surface::gravel);
    auto &h = c.handling;
    h.build.model = i;
    double rpm = h.shaft(5);
    h.build.shortGears = true;
    require(std::abs(h.shaft(5) - rpm * 1.22) < 1e-8, "short gear ratio");
    h.build.shortGears = false;
    require(h.shaft(5) == rpm, "gear undo");
    if (i) {
      h.build.low = true;
      require(h.shaft(5) > rpm, "transfer case");
      h.build.low = false;
    }
    if (i) {
      auto uphill = c, downhill = c;
      uphill.speed = downhill.speed = 4;
      uphill.step({}, .1);
      downhill.step({}, -.1);
      require(uphill.speed < downhill.speed, "road grade");
    }
    for (int t = 0; t < 240; t++)
      c.step({0, true});
    require(!h.stopped() && c.speed > 3, "drive wheels");
    c.step(down);
    require(!h.reversing, "premature reverse");
    for (int t = 0; t < 120 && !h.stopped(); t++)
      c.step(down);
    require(h.stopped() && !h.reversing && c.speed > 0, "sliding lock");
    auto hold = c;
    for (int t = 0; t < 400; t++)
      hold.step(down);
    require(hold.speed == 0 && !hold.handling.reversing, "brake hold reversed");
    c.step({});
    c.step(down);
    require(h.reversing && c.speed > 0 && h.omega[0] < 0,
            "reverse before chassis stop");
    for (int t = 0; t < 600; t++)
      c.step(down);
    require(c.speed < 0 && c.speed >= -6, "reverse speed");
    frame.draw(c, &road);
    frame.draw(c, &road, Camera::cockpit);
    auto turn = down;
    turn.turn = 1;
    for (int t = 0; t < 30; t++)
      c.step(turn);
    require(c.yaw < 0, "reverse yaw");
    for (int t = 0; t < 240; t++)
      c.step({0, true});
    require(c.speed > 0 && !h.reversing, "forward recovery");
    auto start = Car::start(Mode::county);
    start.handling.build.model = i;
    road.drive(start, down);
    require(start.z < 0 && start.handling.reversing, "reverse at spawn");
    frame.draw(start, &road, Camera::chase, {1.13f, -.08f, -3});
    if (previews)
      frame.save("vehicle-" + std::to_string(i) + ".ppm");
  }
}
void verifyHandling() {
  auto parked = Car::start(Mode::county);
  parked.step({1});
  require(parked.handling.steer > 0 && parked.handling.steer < .03,
          "instant steering lock");
  for (int i = 1; i < 30; i++)
    parked.step({1});
  auto &h = parked.handling;
  require(parked.yaw == 0 && h.wheelAngle(1) > h.steer &&
              h.steer > h.wheelAngle(-1) && h.steer > .53 && h.steer < .55 &&
              Handling::lock(20) < .05,
          "steering geometry");
  for (int i = 0; i < 21; i++)
    parked.step({});
  require(h.steer == 0, "steering return");
  double pavement = 0;
  for (auto surface : {Surface::pavement, Surface::gravel}) {
    Car base = Car::start(Mode::braking, surface);
    auto c = base;
    int ticks = 0;
    double low = 0;
    while (c.speed > 0 && ticks < 600) {
      c.step({0, false, true});
      low = std::min(low, c.handling.pitch.angle);
      ++ticks;
    }
    require(c.speed == 0 && c.handling.gear == 1 && low < -.03,
            "braking response");
    double decel = std::min(7.5, Handling::grip(surface));
    // Sum the positive post-step speeds independently.
    int n = int(std::ceil(12 * hz / decel)) - 1;
    double expected = (12. * n - decel * n * (n + 1) / (2 * hz)) / hz;
    require(std::abs(c.z - expected) < 1e-8, "stopping distance");
    if (surface == Surface::pavement)
      pavement = c.z;
    else
      require(c.z > pavement, "surface ordering");
    std::cout << (surface == Surface::pavement ? "pavement" : "gravel") << " "
              << c.z << " m, " << ticks << " ticks, pitch " << low << " rad\n";
    for (int rate : {30, 60, 144}) {
      Clock clock;
      Car r = base;
      int tick = 0;
      for (int i = 0; i < rate * 3; i++)
        clock.advance((i + 1) * 1000000000LL / rate - i * 1000000000LL / rate,
                      [&] {
                        r.step({0, false, true});
                        if (++tick == ticks)
                          require(r == c, "braking cadence");
                      });
      require(tick == 360 && r.z == c.z, "brake hold");
    }
    for (int i = 0; i < hz * 2; i++)
      c.step({});
    require(std::abs(c.handling.pitch.angle) < 1e-6, "suspension settling");
    auto demo = Car::start(Mode::slalom, surface);
    for (int i = 0; i < 1800; i++)
      demo.step(demonstration(demo));
    require(demo.result == Result::finished && demo.passed == 4 &&
                demo.speed == 0,
            "handling slalom");
    auto corner = base;
    for (int i = 0; i < 30; i++)
      corner.step({1});
    require(corner.handling.roll.angle < -.01 && corner.yaw > 0,
            "cornering roll");
    auto combined = base;
    combined.step({1, false, true});
    require(combined.yaw < corner.yaw / 30, "shared grip budget");
    Handling engine;
    double speed = 0;
    for (int i = 0; i < hz * 8; i++)
      engine.update(speed, {0, true}, surface);
    require(engine.gear == 3 && speed > 20 && engine.rpm > 2200, "upshifts");
    for (int i = 0; i < hz * 7; i++)
      engine.update(speed, {0, false, true}, surface);
    require(engine.gear == 1 && speed == 0 && engine.rpm == 850, "downshifts");
  }
}
void verify() {
  verifyHandling();
  std::array<Car, 1200> reference{};
  Car c = Car::start(Mode::control);
  for (int t = 0; t < 1200; t++) {
    c.step(tape(t));
    reference[t] = c;
  }
  for (int rate : {30, 60, 144}) {
    Clock clock;
    Car replay = Car::start(Mode::control);
    int tick = 0;
    for (int frame = 0; frame < 10 * rate; frame++) {
      clock.advance(
          (frame + 1) * 1000000000LL / rate - frame * 1000000000LL / rate, [&] {
            require(tick < 1200, "extra tick");
            replay.step(tape(tick));
            require(replay == reference[tick], "display pacing changed state");
            tick++;
          });
    }
    require(tick == 1200 && replay == Car::start(Mode::control),
            "tick count or reset");
  }
  for (int i : {360, 440, 520, 600, 680, 1000, 1081}) {
    auto a = reference[i - 1];
    std::cout << i << " " << a.x << " " << a.z << " " << a.speed << " " << a.yaw
              << " " << a.passed << "\n";
  }
  auto stop = reference[999];
  require(stop.result == Result::finished && stop.speed == 0 &&
              stop.passed == 4 && std::abs(stop.z - 65.58589) < .001 &&
              std::abs(stop.x - .16735) < .001 && std::abs(stop.yaw) < 1e-8,
          "cone run");
  for (int i = 0; i < 600; i++)
    c.step({0, true});
  require(c.result == Result::missed, "straight line bypass");
  c.step({0, false, false, true});
  require(c == Car::start(Mode::control), "reset after failure");
  Frame f;
  f.draw(stop);
  auto image = f.rgb;
  f.draw(reference[410]);
  require(image != f.rgb, "frozen frame");
  f.draw(stop);
  require(image == f.rgb, "unstable redraw");
}
void measure() {
  Frame f;
  Car c = Car::start(Mode::control);
  std::vector<double> times;
  times.reserve(500);
  unsigned digest = 0;
  for (int i = 0; i < 550; i++) {
    for (int j = 0; j < 2; j++)
      c.step(tape(i * 2 + j));
    auto start = Timer::now();
    f.draw(c);
    auto end = Timer::now();
    if (i >= 50)
      times.push_back(
          std::chrono::duration<double, std::milli>(end - start).count());
    for (auto p : f.rgb)
      digest = digest * 31u + p;
  }
  std::sort(times.begin(), times.end());
  std::cout << "render ms median " << (times[249] + times[250]) / 2 << " p95 "
            << times[474] << " p99 " << times[494] << " checksum " << digest
            << "\n";
}
#ifdef WHEEL_DISPLAY
void play(bool smoke, unsigned seed) {
  SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
  if (SDL_Init(SDL_INIT_VIDEO))
    throw std::runtime_error(SDL_GetError());
  auto win =
      SDL_CreateWindow("For the Love of the Wheel", SDL_WINDOWPOS_CENTERED,
                       SDL_WINDOWPOS_CENTERED, 960, 540, 0);
  if (!win)
    throw std::runtime_error(SDL_GetError());
  Frame f;
  auto src = SDL_CreateRGBSurfaceWithFormatFrom(
      f.rgb.data(), 480, 270, 32, 480 * 4, SDL_PIXELFORMAT_ARGB8888);
  if (!src)
    throw std::runtime_error(SDL_GetError());
  Clock clock;
  Road road = Road::county(seed);
  Car c = Car::start(Mode::county);
  Garage garage;
  MailFile ledger;
  Mail mail;
  bool parked = false;
  if (!smoke) {
    auto dir = SDL_GetPrefPath("DRE", "Wheel");
    if (!dir)
      throw std::runtime_error(SDL_GetError());
    garage.file = std::filesystem::path(dir) / "birch-falls.sav";
    ledger.file = std::filesystem::path(dir) / "bf-mail-01.sav";
    SDL_free(dir);
    mail = ledger.load();
    parked = garage.load(c, road);
  }
  atlas::County world;
  world.aim(atlas::mailTarget(mail));
  bool useAtlas = true;
  bool workshop = parked && Garage::inside(c);
  if (!parked) {
    c.yaw = std::numbers::pi / 2;
    c.z = 1;
  }
  Look display{1.12f, -.05f, 1};
  Build selectedBuild = c.handling.build;
  Surface selected = c.surface;
  int replay = -1;
  bool demo = false;
  Camera camera = Camera::chase;
  std::array<Look, 2> views{};
  bool captured = true;
  auto capture = [&](bool on) {
    captured = on;
    // Window-relative events still work on video drivers without capture.
    SDL_SetRelativeMouseMode(on ? SDL_TRUE : SDL_FALSE);
  };
  capture(true);
  if (smoke) {
    SDL_Event motion{};
    motion.type = SDL_MOUSEMOTION;
    motion.motion.xrel = 80;
    motion.motion.yrel = -20;
    SDL_Event scroll{};
    scroll.type = SDL_MOUSEWHEEL;
    scroll.wheel.y = 2;
    require(SDL_PushEvent(&motion) == 1 && SDL_PushEvent(&scroll) == 1,
            "mouse event injection");
  }
  auto then = Timer::now();
  FrameRate rate{then};
  bool hints = true, wasCaptured = true;
  bool run = true;
  do {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (world.chart && event.type != SDL_QUIT) {
        int &sel = world.selection;
        if (event.type == SDL_MOUSEBUTTONDOWN &&
            event.button.button == SDL_BUTTON_LEFT)
          sel = atlas::pick(f, event.button.x / 2, event.button.y / 2, sel);
        if (event.type == SDL_MOUSEWHEEL)
          sel = (sel + (event.wheel.y > 0 ? 55 : 5)) % 60;
        if (event.type == SDL_KEYDOWN && !event.key.repeat) {
          auto key = event.key.keysym.sym;
          if (key == SDLK_LEFT || key == SDLK_RIGHT)
            sel = (sel + (key == SDLK_LEFT ? 55 : 5)) % 60;
          if (key == SDLK_UP || key == SDLK_DOWN)
            sel = sel / 5 * 5 + (sel % 5 + (key == SDLK_UP ? 4 : 1)) % 5;
          if (key == SDLK_RETURN || key == SDLK_f || key == SDLK_F2 ||
              key == SDLK_ESCAPE) {
            if (key == SDLK_RETURN || key == SDLK_f) {
              world.aim(sel);
              world.tour = false;
              if (key == SDLK_f)
                world.place(c, sel);
            }
            world.chart = false;
            capture(wasCaptured);
            clock = {};
            then = Timer::now();
          }
        }
        continue;
      }
      auto &look = workshop ? display : views[static_cast<size_t>(camera)];
      if (event.type == SDL_MOUSEMOTION && captured)
        look.move(workshop ? Camera::chase : camera, event.motion.xrel,
                  event.motion.yrel);
      if (event.type == SDL_MOUSEWHEEL && captured) {
        float steps = event.wheel.y;
#if SDL_VERSION_ATLEAST(2, 0, 18)
        if (event.wheel.preciseY != 0)
          steps = event.wheel.preciseY;
#endif
        look.scroll(event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -steps
                                                                    : steps);
      }
      if (event.type == SDL_MOUSEBUTTONDOWN &&
          event.button.button == SDL_BUTTON_MIDDLE)
        look = workshop ? Look{1.12f, -.05f, 1} : Look{};
      if (event.type == SDL_QUIT)
        run = false;
      if (event.type == SDL_KEYDOWN && !event.key.repeat) {
        auto k = event.key.keysym.sym;
        if (!workshop && !parked && c.mode == Mode::county) {
          if (k == SDLK_k) {
            useAtlas = !useAtlas;
            demo = false;
            road.traffic = {};
            road.shutter = 0;
            world.place(c, 0);
            views = {};
            continue;
          }
          if (useAtlas) {
            if (k == SDLK_F2) {
              world.chart = true;
              world.selection = world.route.target;
              wasCaptured = captured;
              capture(false);
              continue;
            }
            if (k == SDLK_t) {
              world.tour = !world.tour;
              c.handling.reversing = false;
              if (world.tour &&
                  atlas::distance(c.x, c.z, world.route.target) < 1)
                world.aim(atlas::mailTarget(mail));
              continue;
            }
            if (k == SDLK_m || k == SDLK_e) {
              Mail next = mail;
              if (!smoke && world.handoff(next, c, k == SDLK_m))
                ledger.save(mail, next);
              continue;
            }
            if (k == SDLK_r) {
              world.place(c, 0);
              world.aim(atlas::mailTarget(mail));
              views = {};
              continue;
            }
            if (k == SDLK_u) {
              world.tour = false;
              c.yaw = std::remainder(c.yaw + std::numbers::pi,
                                     2 * std::numbers::pi);
              continue;
            }
            if (k == SDLK_g || k == SDLK_n)
              continue;
          }
        }
        if (k == SDLK_F1)
          hints = !hints;
        if (k == SDLK_TAB)
          capture(!captured);

        if (!workshop && k == SDLK_c)
          toggle(camera);
        if (k == SDLK_ESCAPE)
          run = false;
        if (!smoke && !parked &&
            ((workshop && !useAtlas && k == SDLK_m) ||
             (!workshop && k == SDLK_e))) {
          ledger.interact(mail, c);
          continue;
        }
        if (k == SDLK_e && !smoke) {
          if (parked) {
            require(garage.retrieve(), "garage record missing");
            parked = false;
          } else if (workshop && garage.park(c, road.seed)) {
            require(garage.load(c, road), "garage save missing");
            parked = true;
            demo = false;
          }
          continue;
        }
        if (parked)
          continue;
        if (workshop && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
          Garage::leave(c);
          world.link = atlas::nearest(c.x, c.z);
          world.aim(atlas::mailTarget(mail));
          road.shutter = 1;
          workshop = false;
          clock = {};
          continue;
        }
        if (c.mode == Mode::county && c.speed == 0 && !demo) {
          auto &b = c.handling.build;
          if (workshop && k == SDLK_v) {
            c.handling = {};
            b.model = (selectedBuild.model + 1) % fleet.size();
          }
          if (workshop && k >= SDLK_0 && k <= SDLK_3)
            b.finish.select(k - SDLK_0);
          if (workshop && k == SDLK_j)
            b.shortGears = !b.shortGears;
          if (b.model) {
            if (k == SDLK_h)
              b.low = !b.low;
            if (k == SDLK_f)
              b.rearOnly = !b.rearOnly;
            if (k == SDLK_x)
              b.locked = !b.locked;
          }
          selectedBuild = b;
        }
        if (workshop)
          continue;
        if (k == SDLK_u)
          road.turnAround(c);
        if (k == SDLK_n || k == SDLK_l || k == SDLK_r || k == SDLK_g ||
            k == SDLK_t || k == SDLK_b || k == SDLK_p) {
          bool county = c.mode == Mode::county;
          if (k == SDLK_n) {
            road = Road::county(road.seed + 1);
            county = true;
          }
          if (k == SDLK_l)
            county = !county;
          demo = k == SDLK_t;
          if (k == SDLK_g)
            selected = selected == Surface::gravel ? Surface::pavement
                                                   : Surface::gravel;
          Mode mode = k == SDLK_b ? Mode::braking
                      : county    ? Mode::county
                                  : Mode::slalom;
          c = k == SDLK_p ? Car::start(Mode::control)
                          : Car::start(mode, selected);
          if (c.mode == Mode::county)
            c.handling.build = selectedBuild;
          if (c.mode == Mode::county && k == SDLK_r) {
            c.z = 1;
            c.yaw = std::numbers::pi / 2;
            views = {};
          }
          replay = k == SDLK_p ? 0 : -1;
          world.tour = false;
          world.link = atlas::nearest(0, 0);
          road.traffic = {};
          road.shutter = 0;
          clock = {};
        }
      }
    }
    auto keys = SDL_GetKeyboardState(nullptr);
    Input manual{keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A],
                 bool(keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]),
                 bool(keys[SDL_SCANCODE_SPACE]), false,
                 bool(keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])};
    auto now = Timer::now();
    clock.advance(
        std::min<std::int64_t>(
            100000000,
            std::chrono::duration_cast<std::chrono::nanoseconds>(now - then)
                .count()),
        [&] {
          if (parked || workshop || world.chart)
            return;
          if (replay >= 0) {
            c.step(tape(replay));
            if (++replay > 1080) {
              c = Car::start(Mode::slalom, selected);
              replay = -1;
            }
          } else if (c.mode == Mode::county) {
            if (useAtlas) {
              if (manual.gas || manual.turn || manual.brake || manual.down)
                world.tour = false;
              world.drive(c, road, manual);
            } else {
              road.animate(c);
              road.drive(c, demo ? mail.tour(road, c) : manual);
            }
            if (!demo && Garage::enter(c))
              workshop = true;
          } else if (demo)
            c.step(demonstration(c));
          else if (c.mode == Mode::braking)
            c.step({0, false, true});
          else
            c.step(manual);
        });
    then = now;
    std::string title = "07   For the Love of the Wheel    ";
    if (c.mode == Mode::county) {
      const auto &b = c.handling.build;
      title += std::string(c.handling.spec().name) + "  ";
      if (b.model) {
        title += b.rearOnly ? "2WD " : "4WD ";
        title += b.low ? "LOW " : "HIGH ";
        if (b.locked)
          title += "LOCK ";
      }
      if (b.shortGears)
        title += "SHORT ";
    }
    if (c.handling.reversing)
      title += "R  ";
    else if (c.speed != 0 && c.handling.stopped())
      title += "WHEELS STOPPED  ";
    if (parked)
      title += "Birch Falls   parked   E retrieve   ";
    else if (workshop)
      title += "Birch Falls   V vehicle   J gearing   E park   ";
    if (!captured)
      title += "Tab mouse    ";
    title += camera == Camera::cockpit ? "C Chase    " : "C Cockpit    ";
    title += c.surface == Surface::gravel ? "Gravel   " : "Pavement   ";
    if (c.mode == Mode::county) {
      title += "Seed " + std::to_string(road.seed) + "   " +
               std::to_string(int(c.z)) + " m   ";
      title += c.result == Result::missed     ? "Off road   R retry"
               : c.result == Result::finished ? "Finish   N next road"
               : demo ? "Tour   U turn   R drive"
                      : "T tour   U turn   N road   L cones   G surface";
    } else if (c.mode == Mode::braking)
      title += "Braking " + std::to_string(int(std::round(c.z * 100))) +
               " cm   G surface   B repeat   R drive";
    else
      title +=
          c.result == Result::missed     ? "Missed   R retry"
          : c.result == Result::finished ? "Clean run!   R reset"
          : replay >= 0 || demo
              ? "Replay"
              : "WASD   G surface   B brakes   T demo   P classic   R reset";
    title += "    " + std::to_string(int(c.speed * 3.6)) + " km/h   " +
             std::to_string(c.passed) +
             (c.mode == Mode::county ? "/" + std::to_string(road.total) : "/4");
    if (c.mode != Mode::control)
      title += "   Gear " +
               (c.handling.reversing ? std::string("R")
                                     : std::to_string(c.handling.gear)) +
               "   " + std::to_string(int(c.handling.rpm)) + " rpm";
    bool exploring = useAtlas && c.mode == Mode::county;
    if (exploring && !workshop && !parked)
      title = std::string("07   For the Love of the Wheel    Saint Alder    ") +
              atlas::names[atlas::district(c.x, c.z) - 1] + "    " +
              c.handling.spec().name + "    F2 map   T tour   K test road";
    SDL_SetWindowTitle(win, title.c_str());
    if (workshop)
      showGarage(f, c, display, parked, mail, useAtlas);
    else if (world.chart)
      atlas::overview(f, world, c);
    else {
      f.draw(c, &road, camera, views[static_cast<size_t>(camera)], false,
             exploring ? &world : nullptr);
      hud(f, c, parked, demo, hints, rate.fps, false, mail, exploring);
      if (exploring && hints && !parked)
        atlas::navigator(f, world, c, mail);
    }
    auto dst = SDL_GetWindowSurface(win);
    if (!dst || SDL_BlitScaled(src, nullptr, dst, nullptr) ||
        SDL_UpdateWindowSurface(win))
      throw std::runtime_error(SDL_GetError());
    rate.presented(Timer::now());
    SDL_Delay(1);
  } while (run && !smoke);
  if (smoke)
    require(views[0].yaw != 0 && views[0].zoom == 2, "mouse event dispatch");
  capture(false);
  SDL_FreeSurface(src);
  SDL_DestroyWindow(win);
  SDL_Quit();
}
#endif
int main(int argc, char **argv) try {
  unsigned seed = 7;
  std::string option;
  for (int i = 1; i < argc; i++) {
    std::string_view flag = argv[i];
    if (flag == "--seed") {
      require(++i < argc, "missing seed");
      std::string_view number = argv[i];
      auto end = number.data() + number.size();
      auto [ptr, error] = std::from_chars(number.data(), end, seed);
      require(error == std::errc{} && ptr == end,
              "expected an unsigned 32-bit seed");
    } else {
      require(option.empty(), "choose one mode");
      option = flag;
    }
  }
  if (option == "--test-park" || option == "--test-retrieve")
    verifyGarage(option == "--test-park");
  else if (option == "--test-pickup" || option == "--test-resume")
    verifyMailSave(option == "--test-resume");
  else if (option == "--mail" || option == "--mail-preview")
    verifyMail(option == "--mail-preview");
  else if (option == "--finish" || option == "--finish-preview")
    verifyFinish(option == "--finish-preview");
  else if (option == "--fleet" || option == "--fleet-preview")
    verifyFleet(option == "--fleet-preview");
  else if (option == "--hud" || option == "--hud-preview") {
    Timer::time_point start{};
    FrameRate rate{start};
    for (int i = 1; i <= 25; i++)
      rate.presented(start + std::chrono::milliseconds(20 * i));
    require(rate.fps == 50, "presentation counter");
    auto road = Road::county(seed);
    auto c = Car::start(Mode::county);
    c.handling.build.model = 4;
    Frame f;
    for (auto camera : {Camera::cockpit, Camera::chase}) {
      f.draw(c, &road, camera);
      auto depth = f.depth;
      auto scene = f.rgb;
      hud(f, c, false, false, false, rate.fps);
      require(f.rgb != scene, "missing FPS");
      auto compact = f.rgb;
      hud(f, c, false, false, true, rate.fps);
      require(f.rgb != compact && depth == f.depth &&
                  std::equal(scene.begin() + 52 * Frame::w, scene.end(),
                             f.rgb.begin() + 52 * Frame::w),
              "HUD bounds");
    }
    if (option == "--hud-preview") {
      c.z = 1;
      c.yaw = std::numbers::pi / 2;
      f.draw(c, &road);
      hud(f, c, false, false, true, rate.fps);
      f.save();
    }
  } else if (option == "--garage") {
    auto road = Road::county(seed);
    auto c = Car::start(Mode::county);
    for (int i = 0; i < 30; i++)
      c.step({1});
    Frame f;
    f.draw(c, &road, Camera::chase, {1.18f, -.04f, -3});
    f.save();
  } else if (option == "--stream")
    verifyStream();
  else if (option == "--shoulder") {
    auto road = Road::county(seed);
    auto c = Car::start(Mode::county);
    c.z = 165;
    c.passed = 1;
    auto p = road.at(c.z);
    c.x = p.x + 5.75;
    c.yaw = std::atan(p.dx);
    Frame f;
    f.draw(c, &road, Camera::chase, {1.22f, -.11f, 4});
    f.save();
  } else if (option == "--cameras")
    verifyCameras();
  else if (option == "--workshop" || option == "--workshop-preview")
    verifyWorkshop(option == "--workshop-preview");
  else if (option == "--traffic" || option == "--traffic-preview")
    verifyTraffic(option == "--traffic-preview");
  else if (option == "--atlas" || option == "--atlas-preview")
    verifyAtlas(option == "--atlas-preview");
  else if (option == "--collisions")
    verifyCollisions();
  else if (option == "--roads")
    verifyRoad();
  else if (option == "--county" || option == "--cockpit") {
    Road road = Road::county(seed);
    auto c = Car::start(Mode::county);
    for (int i = 0; i < 2000 && c.z < 73; i++)
      road.drive(c, road.pilot(c));
    require(c.z >= 73, "county preview did not reach marker");
    Frame f;
    f.draw(c, &road, option == "--cockpit" ? Camera::cockpit : Camera::chase);
    f.save();
  } else if (option == "--test")
    verify();
  else if (option == "--frames")
    measure();
  else if (option == "--gravel") {
    Car c = Car::start(Mode::slalom, Surface::gravel);
    for (int i = 0; i < 490; i++)
      c.step(demonstration(c));
    Frame f;
    f.draw(c);
    f.save();
  } else if (option == "--snapshot") {
    Car c = Car::start(Mode::control);
    for (int i = 0; i < 360; i++)
      c.step(tape(i));
    Frame f;
    f.draw(c);
    f.save();
  }
#ifdef WHEEL_DISPLAY
  else if (option.empty() || option == "--smoke")
    play(option == "--smoke", seed);
#endif
  else
    throw std::runtime_error("Use --fleet, --fleet-preview, --garage, "
                             "--stream, --shoulder, --cameras, --roads, "
                             "--county, --cockpit, --test, "
                             "--snapshot, --gravel or --frames");
  return 0;
} catch (const std::exception &e) {
  std::cerr << e.what() << "\n";
  return 1;
}
