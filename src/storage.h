#pragma once
#include "game.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <system_error>
namespace fs = std::filesystem;
inline uint32_t checksum(const char *buf, size_t len) {
  uint32_t c = 2166136261U;
  for (size_t i = 0; i < len; i++)
    c = (c ^ uint8_t(buf[i])) * 16777619;
  return c;
}
inline bool valid(const Factory &f) {
  if (f.tier < 1 || f.tier > 5 || f.day < 0 || f.day > 100000 || f.tick < 0 ||
      f.tick > DAY || f.closed != (f.tick == DAY) ||
      !std::memchr(f.company, 0, sizeof f.company) ||
      !(f.zoom >= .75 && f.zoom <= 2.5) ||
      !(std::abs(f.camX) <= 3000 && std::abs(f.camY) <= 3000) ||
      f.powerSteps < 0 || f.powerSteps > 1000)
    return false;
  for (int k = 0; k < TechCount; k++)
    if (f.has(k) && studies[k].excludes >= 0 && f.has(studies[k].excludes))
      return false;
  for (auto &job : f.jobs)
    if (job.id < -1 || job.id > GO)
      return false;
  for (auto &d : f.docks) {
    if (d.stock < 0 || d.stock > 120 || d.truck < 0 || d.truck > 60 ||
        d.qty < 0 || d.qty > 60 || d.raw < 1 || d.raw > 7)
      return false;
    for (int k : d.cargo)
      if (k < 0 || k > 32)
        return false;
    for (int k : d.order)
      if (k < 0 || k > 32)
        return false;
  }
  array<int, N> occ{};
  for (int i = 0; i < L; i++) {
    auto &v = f.b[i];
    if (!v.kind)
      continue;
    if (v.kind < 0 || v.kind > Tunnel || unsigned(v.dir) > 3 || v.link < -1 ||
        v.link >= L || v.span < -1 || v.span >= N || v.mode < 0 || v.mode > 2)
      return false;
    if (i < N && occ[i]++)
      return false;
    if (v.machine()) {
      if (i >= N || i % W == W - 1 || i / W == H - 1)
        return false;
      for (int j : {1, W, W + 1})
        if (occ[i + j]++)
          return false;
      for (int p : v.ports)
        if (unsigned(p) >= 8)
          return false;
    }
    for (auto &q : v.q)
      if (unsigned(q.item) > 32 || unsigned(q.count) > 60 ||
          (!q.item) != (!q.count))
        return false;
    for (auto &c : v.ch)
      for (int r : {c.pin, c.last, c.run})
        if (unsigned(r) > recipeCount)
          return false;
  }
  return true;
}
inline bool readGame(fs::path p, Factory &out) {
  std::ifstream in(p, std::ios::binary);
  char sig[4];
  uint32_t expected;
  if (!in.read(sig, 4) || std::memcmp(sig, "DP03", 4) ||
      !in.read((char *)&expected, 4))
    return false;
  Factory tmp;
  if (!in.read((char *)static_cast<Data *>(&tmp), sizeof(Data)) ||
      unsigned(tmp.day) > 100000 || unsigned(tmp.closed) > 1)
    return false;
  tmp.log.resize(tmp.day + tmp.closed);
  if (!in.read((char *)tmp.b.data(), sizeof(Node) * L) ||
      (!tmp.log.empty() &&
       !in.read((char *)tmp.log.data(), tmp.log.size() * sizeof(Report))) ||
      in.peek() != EOF)
    return false;
  uint32_t real =
      checksum((char *)static_cast<Data *>(&tmp), sizeof(Data)) ^
      checksum((char *)tmp.b.data(), sizeof(Node) * L) ^
      checksum((char *)tmp.log.data(), tmp.log.size() * sizeof(Report));
  if (expected != real || !valid(tmp))
    return false;
  tmp.rebuild();
  out = std::move(tmp);
  return true;
}
inline bool storeGame(fs::path p, const Factory &f) {
  if (!valid(f))
    return false;
  std::error_code ec;
  fs::create_directories(p.parent_path(), ec);
  fs::path temp = p;
  temp += ".tmp";
  std::ofstream out(temp, std::ios::binary | std::ios::trunc);
  uint32_t sum =
      checksum((const char *)static_cast<const Data *>(&f), sizeof(Data)) ^
      checksum((const char *)f.b.data(), sizeof(Node) * L) ^
      checksum((const char *)f.log.data(), f.log.size() * sizeof(Report));
  out.write("DP03", 4)
      .write((char *)&sum, 4)
      .write((const char *)static_cast<const Data *>(&f), sizeof(Data))
      .write((const char *)f.b.data(), sizeof(Node) * L);
  if (!f.log.empty())
    out.write((const char *)f.log.data(), f.log.size() * sizeof(Report));
  out.close();
  Factory verify;
  if (!out || !readGame(temp, verify))
    return false;
  fs::rename(temp, p, ec);
  return !ec;
}
