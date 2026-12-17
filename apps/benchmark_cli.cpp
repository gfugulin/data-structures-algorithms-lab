#include "csel/benchmark.hpp"
#include "csel/int_vector.hpp"
#include "csel/search.hpp"
#include "csel/sorting.hpp"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;
struct Options {
  std::string algorithm = "quick", distribution = "random", scenario = "hit", csv;
  std::string commit = CSEL_CONFIG_REVISION;
  std::size_t n = 1000, repetitions = 10, budget_seconds = 60;
  std::uint32_t seed = 12345;
  bool metrics = false, suite = false, reserve = false;
};
const std::vector<std::string> algorithms = {"intvector", "std-vector", "linear", "binary", "std-find", "std-lower-bound", "insertion", "merge", "quick", "std-sort"};
bool is_search(std::string_view a) { return a == "linear" || a == "binary" || a == "std-find" || a == "std-lower-bound"; }
bool is_append(std::string_view a) { return a == "intvector" || a == "std-vector"; }
std::uint64_t parse_unsigned(std::string_view value, std::uint64_t max) {
  std::uint64_t result = 0;
  const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
  if (value.empty() || parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() || result > max)
    throw std::invalid_argument("invalid numeric argument");
  return result;
}
void usage() {
  std::cout << "Usage: csel_bench list | info | growth [--size N] | run [--algorithm NAME | --suite] [--distribution NAME] [--size N] [--seed N] [--repetitions N] [--scenario hit|miss] [--reserve] [--metrics] [--budget-seconds N] [--csv PATH]\n";
}
Options parse(int argc, char** argv) {
  Options o;
  bool algorithm_set = false;
  for (int i = 2; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--suite") { o.suite = true; continue; }
    if (arg == "--metrics") { o.metrics = true; continue; }
    if (arg == "--reserve") { o.reserve = true; continue; }
    if (i + 1 >= argc) throw std::invalid_argument("missing argument value");
    const std::string value = argv[++i];
    if (arg == "--algorithm") { o.algorithm = value; algorithm_set = true; }
    else if (arg == "--distribution") o.distribution = value;
    else if (arg == "--size") o.n = static_cast<std::size_t>(parse_unsigned(value, 1000000));
    else if (arg == "--seed") o.seed = static_cast<std::uint32_t>(parse_unsigned(value, std::numeric_limits<std::uint32_t>::max()));
    else if (arg == "--repetitions") o.repetitions = static_cast<std::size_t>(parse_unsigned(value, 100));
    else if (arg == "--budget-seconds") o.budget_seconds = static_cast<std::size_t>(parse_unsigned(value, 3600));
    else if (arg == "--scenario") o.scenario = value;
    else if (arg == "--csv") o.csv = value;
    else throw std::invalid_argument("unknown option: " + arg);
  }
  if (o.repetitions == 0 || o.n == 0 || o.budget_seconds == 0) throw std::invalid_argument("size, repetitions and budget must be positive");
  if (o.scenario != "hit" && o.scenario != "miss") throw std::invalid_argument("scenario must be hit or miss");
  if (std::find(algorithms.begin(), algorithms.end(), o.algorithm) == algorithms.end()) throw std::invalid_argument("unknown algorithm");
  if (o.suite && algorithm_set) throw std::invalid_argument("--suite and --algorithm cannot be combined");
  return o;
}
std::uint64_t checksum(const std::vector<int>& values) {
  std::uint64_t h = 14695981039346656037ull;
  for (int value : values) { h ^= static_cast<std::uint32_t>(value); h *= 1099511628211ull; }
  return h;
}
struct Result {
  std::int64_t ns = 0;
  std::size_t operations = 0;
  bool valid = true;
  csel::AlgorithmMetrics metrics;
  std::optional<std::size_t> capacity_changes, final_capacity;
  std::optional<std::uint64_t> query_checksum;
  std::optional<std::uint64_t> search_data_checksum;
};
void sort_values(std::string_view algorithm, std::span<int> data, csel::AlgorithmMetrics* m) {
  if (algorithm == "insertion") csel::insertion_sort(data, m);
  else if (algorithm == "merge") csel::merge_sort(data, m);
  else if (algorithm == "quick") csel::quick_sort(data, m);
  else if (algorithm == "std-sort") std::sort(data.begin(), data.end());
  else throw std::invalid_argument("unknown sort");
}
std::optional<std::size_t> find_value(std::string_view algorithm, const std::vector<int>& data, int target, csel::AlgorithmMetrics* m) {
  if (algorithm == "linear") return csel::linear_search(data, target, m);
  if (algorithm == "binary") return csel::binary_search_first(data, target, m);
  if (algorithm == "std-find") {
    const auto it = std::find(data.begin(), data.end(), target);
    return it == data.end() ? std::nullopt : std::optional<std::size_t>(static_cast<std::size_t>(it - data.begin()));
  }
  const auto it = std::lower_bound(data.begin(), data.end(), target);
  return it == data.end() || *it != target ? std::nullopt : std::optional<std::size_t>(static_cast<std::size_t>(it - data.begin()));
}
Result run_one(const Options& o, const std::string& algorithm, const std::vector<int>& input) {
  Result r;
  Clock::time_point begin, end;
  if (is_append(algorithm)) {
    r.operations = input.size();
    if (algorithm == "intvector") {
      csel::IntVector data;
      if (o.reserve) data.reserve(input.size());
      begin = Clock::now(); for (int value : input) data.push_back(value); end = Clock::now();
      r.valid = data.size() == input.size() && std::equal(input.begin(), input.end(), data.view().begin());
      if (o.metrics) {
        csel::IntVector sample; std::size_t changes = 0;
        if (o.reserve) { sample.reserve(input.size()); ++changes; }
        for (int value : input) { const auto before = sample.capacity(); sample.push_back(value); if (sample.capacity() != before) ++changes; }
        r.capacity_changes = changes; r.final_capacity = sample.capacity();
      }
    } else {
      std::vector<int> data;
      if (o.reserve) data.reserve(input.size());
      begin = Clock::now(); for (int value : input) data.push_back(value); end = Clock::now();
      r.valid = data == input;
      if (o.metrics) {
        std::vector<int> sample; std::size_t changes = 0;
        if (o.reserve) { sample.reserve(input.size()); ++changes; }
        for (int value : input) { const auto before = sample.capacity(); sample.push_back(value); if (sample.capacity() != before) ++changes; }
        r.capacity_changes = changes; r.final_capacity = sample.capacity();
      }
    }
  } else if (is_search(algorithm)) {
    auto data = input;
    // All search implementations receive the same sorted sequence; preprocessing is untimed.
    std::sort(data.begin(), data.end());
    r.search_data_checksum = checksum(data);
    // Both families repeat the same 16 equally weighted target positions.
    const auto batch = algorithm == "binary" || algorithm == "std-lower-bound" ? std::size_t{4096}
        : std::max<std::size_t>(16, (std::min<std::size_t>(512, 1000000 / input.size()) / 16) * 16);
    std::vector<int> targets(batch);
    for (std::size_t i = 0; i < batch; ++i) targets[i] = o.scenario == "hit" ? input[((i % 16) * (input.size() - 1)) / 15] : -1;
    const std::vector<int> query_set(targets.begin(), targets.begin() + 16);
    r.query_checksum = checksum(query_set);
    std::vector<std::optional<std::size_t>> actual(batch), expected(batch);
    for (std::size_t i = 0; i < batch; ++i) expected[i] = find_value(algorithm == "binary" || algorithm == "std-lower-bound" ? "std-lower-bound" : "std-find", data, targets[i], nullptr);
    const auto run_batch = [&](auto search) {
      for (std::size_t i = 0; i < batch; ++i) actual[i] = search(targets[i]);
    };
    begin = Clock::now();
    if (algorithm == "linear") run_batch([&](int target) { return csel::linear_search(data, target); });
    else if (algorithm == "binary") run_batch([&](int target) { return csel::binary_search_first(data, target); });
    else if (algorithm == "std-find") run_batch([&](int target) -> std::optional<std::size_t> {
      const auto it = std::find(data.begin(), data.end(), target);
      return it == data.end() ? std::nullopt : std::optional<std::size_t>(static_cast<std::size_t>(it - data.begin()));
    });
    else run_batch([&](int target) -> std::optional<std::size_t> {
      const auto it = std::lower_bound(data.begin(), data.end(), target);
      return it == data.end() || *it != target ? std::nullopt : std::optional<std::size_t>(static_cast<std::size_t>(it - data.begin()));
    });
    end = Clock::now();
    r.operations = batch; r.valid = actual == expected;
    if (o.metrics && (algorithm == "linear" || algorithm == "binary"))
      for (int target : targets) (void)find_value(algorithm, data, target, &r.metrics);
  } else {
    auto data = input, expected = input;
    std::sort(expected.begin(), expected.end());
    begin = Clock::now(); sort_values(algorithm, data, nullptr); end = Clock::now();
    r.operations = 1; r.valid = data == expected;
    if (o.metrics && algorithm != "std-sort") { data = input; sort_values(algorithm, data, &r.metrics); r.valid = r.valid && data == expected; }
  }
  r.ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count();
  return r;
}
void write_row(std::ostream& out, const Options& o, const std::string& a, std::size_t rep, std::uint64_t hash, const Result& r, std::string_view status, std::string_view reason = "") {
  const bool measured = status == "measured";
  const auto experiment = is_append(a) ? "EXP-002" : (is_search(a) ? "EXP-003" : "EXP-004");
  out << experiment << ',' << o.commit << ',' << a << ',' << o.distribution << ',' << o.n << ',' << o.seed << ',' << rep << ',';
  if (measured) out << r.ns;
  out << ','; if (measured) out << r.operations;
  out << ','; if (measured || status == "failed") out << (r.valid ? "true" : "false");
  out << ',' << status << ",unknown," << (is_search(a) ? o.scenario : "") << ',' << (is_append(a) ? (o.reserve ? "reserved" : "unreserved") : "") << ',' << hash;
  const bool has_metrics = measured && o.metrics && (a == "linear" || a == "binary" || a == "insertion" || a == "merge" || a == "quick");
  out << ','; if (has_metrics) out << r.metrics.comparisons;
  out << ','; if (has_metrics && !is_search(a)) out << r.metrics.writes;
  out << ','; if (has_metrics && a == "insertion") out << r.metrics.shifts;
  out << ','; if (has_metrics && a == "merge") out << r.metrics.auxiliary_writes;
  out << ','; if (has_metrics && a == "quick") out << r.metrics.partitions;
  out << ','; if (has_metrics && (a == "merge" || a == "quick")) out << r.metrics.max_recursion_depth;
  out << ','; if (has_metrics) out << r.metrics.iterations;
  out << ','; if (has_metrics && a == "quick") out << r.metrics.swaps;
  out << ','; if (has_metrics && (a == "quick" || a == "merge")) out << r.metrics.recursive_calls;
  out << ','; if (measured && r.capacity_changes) out << *r.capacity_changes;
  out << ','; if (measured && r.final_capacity) out << *r.final_capacity;
  out << ',' << reason << ',' << CSEL_CONFIG_TYPE << ',';
  if (measured && is_search(a)) out << r.operations;
  out << ','; if (measured && r.query_checksum) out << *r.query_checksum;
  out << ','; if (measured && r.search_data_checksum) out << *r.search_data_checksum;
  out << ",configuration_only," << CSEL_CONFIG_DIRTY;
  out << '\n';
  out.flush();
}
}
int main(int argc, char** argv) {
  try {
    if (argc == 1 || std::string_view(argv[1]) == "--help") { usage(); return 0; }
    if (std::string_view(argv[1]) == "list") { if (argc != 2) throw std::invalid_argument("list takes no arguments"); for (const auto& a : algorithms) std::cout << a << '\n'; return 0; }
    if (std::string_view(argv[1]) == "info") { if (argc != 2) throw std::invalid_argument("info takes no arguments"); std::cout << CSEL_CONFIG_REVISION << ',' << CSEL_CONFIG_DIRTY << ',' << CSEL_CONFIG_TYPE << '\n'; return 0; }
    if (std::string_view(argv[1]) == "growth") {
      if (argc != 2 && (argc != 4 || std::string_view(argv[2]) != "--size")) throw std::invalid_argument("growth accepts only --size N");
      const auto n = argc == 2 ? std::size_t{1000} : static_cast<std::size_t>(parse_unsigned(argv[3], 1000000));
      csel::IntVector data;
      std::cout << "size,capacity\n0,0\n";
      for (std::size_t i = 0; i < n; ++i) {
        const auto before = data.capacity(); data.push_back(static_cast<int>(i));
        if (data.capacity() != before) std::cout << data.size() << ',' << data.capacity() << '\n';
      }
      return 0;
    }
    if (std::string_view(argv[1]) != "run") throw std::invalid_argument("expected list or run");
    const auto o = parse(argc, argv);
    const auto input = csel::bench::dataset(o.distribution, o.n, o.seed);
    std::ofstream file;
    if (!o.csv.empty()) { if (std::filesystem::exists(o.csv)) throw std::runtime_error("CSV already exists"); file.open(o.csv); if (!file) throw std::runtime_error("cannot open CSV"); }
    auto& out = o.csv.empty() ? std::cout : file;
    out << "experiment_id,commit,algorithm,distribution,n,seed,repetition,elapsed_ns,operations,valid,status,dirty,scenario,reservation,dataset_checksum,comparisons,writes,shifts,auxiliary_writes,partitions,max_recursion_depth,iterations,swaps,recursive_calls,capacity_changes,final_capacity,reason,build_type,batch_size,query_set_checksum,search_data_checksum,provenance,configured_dirty\n";
    auto order = o.suite ? algorithms : std::vector<std::string>{o.algorithm};
    std::mt19937 order_rng(o.seed);
    bool ok = true;
    const auto deadline = Clock::now() + std::chrono::seconds(o.budget_seconds);
    for (std::size_t rep = 0; rep < o.repetitions + 2; ++rep) {
      std::shuffle(order.begin(), order.end(), order_rng);
      for (const auto& algorithm : order) {
        if (algorithm == "insertion" && o.n > 10000) { if (rep >= 2) write_row(out, o, algorithm, rep - 2, checksum(input), {}, "skipped", "quadratic_size_limit"); continue; }
        if (Clock::now() >= deadline) { if (rep >= 2) write_row(out, o, algorithm, rep - 2, checksum(input), {}, "skipped", "runtime_budget"); continue; }
        try {
          const auto result = run_one(o, algorithm, input);
          if (!result.valid) ok = false;
          if (rep >= 2) write_row(out, o, algorithm, rep - 2, checksum(input), result, result.valid ? "measured" : "failed", result.valid ? "" : "validation_failed");
        } catch (const std::bad_alloc&) {
          ok = false;
          Result failed; failed.valid = false;
          if (rep >= 2) write_row(out, o, algorithm, rep - 2, checksum(input), failed, "failed", "allocation_failed");
        } catch (const std::exception&) {
          ok = false;
          Result failed; failed.valid = false;
          if (rep >= 2) write_row(out, o, algorithm, rep - 2, checksum(input), failed, "failed", "execution_error");
        }
      }
    }
    if (!out) throw std::runtime_error("CSV write failed");
    return ok ? 0 : 2;
  } catch (const std::exception& error) { std::cerr << "error: " << error.what() << '\n'; return 1; }
}
