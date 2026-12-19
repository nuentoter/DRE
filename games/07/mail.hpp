#pragma once
#include "garage.hpp"
#include <string>

namespace wheel {
struct Address {
  int metre;
  const char *name;
  unsigned paint;
};
inline constexpr std::array addresses{Address{160, "pine lodge", 0xb34533},
                                      Address{320, "mill depot", 0x247174},
                                      Address{544, "ridge farm", 0xb97825}};

// A single ordered contract. The paid balance is derived from completion
// so an interrupted write cannot separate the final stop from its reward.
struct Mail {
  static constexpr int reward = 150;
  int delivered = -1;
  bool active() const {
    return delivered >= 0 && delivered < int(addresses.size());
  }
  int cash() const { return delivered == int(addresses.size()) ? reward : 0; }
  bool ready(const Car &c) const {
    return active() && c.mode == Mode::county && c.result == Result::running &&
           c.speed == 0 && std::abs(addresses[delivered].metre - c.z) <= 6;
  }
  bool interact(const Car &c) {
    if (delivered == -1 && Garage::inside(c) && Garage::inBay(c)) {
      delivered = 0;
      return true;
    }
    if (!ready(c))
      return false;
    ++delivered;
    return true;
  }
  Input tour(const Road &road, const Car &c) const {
    Input input = road.pilot(c);
    if (!active())
      return input;
    double ahead =
        (addresses[delivered].metre - c.z) * (std::cos(c.yaw) < 0 ? -1 : 1);
    double brake = c.surface == Surface::gravel ? 3.8 : 6.8;
    if (std::abs(ahead) <= 4 ||
        (ahead > 0 && ahead <= 3 + c.speed * c.speed / (2 * brake))) {
      input.gas = false;
      input.brake = true;
    }
    return input;
  }
  std::string status(const Car &c) const {
    if (cash())
      return "3/3 paid " + std::to_string(cash()) + " usd";
    if (!active())
      return "M load 3 parcels / " + std::to_string(reward) + " usd";
    auto stop = addresses[delivered];
    double distance = stop.metre - c.z;
    std::string line =
        std::to_string(delivered + 1) + "/3  " + stop.name + "  ";
    if (ready(c))
      return line + "E deliver";
    if (std::abs(distance) <= 6)
      return line + "SPACE stop";
    if (distance * std::cos(c.yaw) < 0)
      line += "U turn  ";
    return line + std::to_string(int(std::round(std::abs(distance)))) + " m";
  }
};
struct MailFile {
  std::filesystem::path file;
  Mail load() const {
    if (!std::filesystem::exists(file))
      return {};
    std::ifstream in(file);
    std::string id;
    Mail saved;
    if (!(in >> id >> saved.delivered) || id != "BF-MAIL-01" ||
        saved.delivered < 0 || saved.delivered > int(addresses.size()) ||
        !(in >> std::ws).eof())
      throw std::runtime_error("Invalid parcel record at " + file.string());
    return saved;
  }
  bool interact(Mail &mail, const Car &c) const {
    Mail next = mail;
    if (!next.interact(c))
      return false;
    save(mail, next);
    return true;
  }
  void save(Mail &mail, const Mail &next) const {
    auto temp = file;
    temp += ".tmp";
    std::ofstream out(temp);
    out << "BF-MAIL-01 " << next.delivered << '\n';
    out.close();
    if (!out)
      throw std::runtime_error("Could not save parcel route");
    std::filesystem::rename(temp, file);
    mail = next;
  }
};
} // namespace wheel
