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
// Контракт v0.3.0. Несовместимая ABI должна остановить сборку до записи слотов.
static_assert(sizeof(Data) == 8696 && sizeof(Node) == 256 && sizeof(Report) == 456);
static_assert(TechCount == 86 && recipeCount == 26 && L == 864);

inline bool validCrossings(const Factory &f) {
  array<bool, L> seen{};
  for (int root = 0; root < N; ++root) {
    const auto &start = f.b[root];
    if (start.span != root || !start.kind) continue;
    int level = start.kind == Bridge ? N : 2*N;
    int i = root;
    for (int count = 0;; ++count) {
      const auto &v = f.b[i];
      if (seen[i] || v.kind != start.kind || v.span != root || v.dir != start.dir)
        return false;
      seen[i] = true;
      if (v.link == -1) {
        if (count < 2 || i >= N) return false;
        break;
      }
      int next = nextCell(i, v.dir);
      if (next < 0 || (v.link != next + level && v.link != next) ||
          (i != root && i < N)) return false;
      i = v.link;
    }
  }
  for (int i = 0; i < L; ++i) {
    const auto &v = f.b[i];
    if (!v.kind) continue;
    if (v.kind == Bridge || v.kind == Tunnel) {
      if (!seen[i]) return false;
    } else if (i >= N || v.span != -1 || v.link != -1)
      return false;
  }
  return true;
}

inline bool valid(const Factory &f) {
  if (f.b.size() != L || (f.prevSpeed != 1 && f.prevSpeed != 2 && f.prevSpeed != 4) ||
      f.tier < 1 || f.tier > 5 || f.day < 0 || f.day > 100000 || f.tick < 0 ||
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
  for (int i = 0; i < 10; ++i) {
    const auto &d = f.docks[i];
    if (d.stock < 0 || d.stock > 120 || d.truck < 0 || d.truck > 60 ||
        d.qty < 0 || d.qty > 60 || d.raw < 1 || d.raw > 7)
      return false;
    if (i < 5 ? (d.stock + d.truck > 120 || d.qty != 0)
              : (d.stock + d.qty > 120 || d.truck > d.qty ||
                 (d.truck == 0) != (d.qty == 0)))
      return false;
    if (d.truck && (d.timer <= 0 || d.wait || !d.built))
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
    for (auto &c : v.ch) {
      if (unsigned(c.state) > 6 || (c.run && (c.left <= 0 || c.left > c.total)))
        return false;
      for (int r : {c.pin, c.last, c.run})
        if (unsigned(r) > recipeCount)
          return false;
    }
  }
  return validCrossings(f);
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
  if (!valid(f) || f.log.size() != size_t(f.day + f.closed))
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
  if (out && readGame(temp, verify)) {
    fs::rename(temp, p, ec);
    if (!ec) return true;
  }
  fs::remove(temp, ec);
  return false;
}
