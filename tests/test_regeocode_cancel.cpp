/**
 * SPDX-FileComment: Tests for the lookup-robustness package
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file test_regeocode_cancel.cpp
 * @brief Tests for the quota file location (AC-1, AC-2) and the
 * cancellable lookup (AC-3).
 * @version 0.1.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert
 * @license MIT License
 */
#include <QtTest>

#include <QTcpServer>
#include <QTcpSocket>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "regeocode/api_adapter.hpp"
#include "regeocode/http_client.hpp"
#include "regeocode/re_geocode_core.hpp"

namespace {
/// A dummy API adapter; the tests never parse a real response.
class DummyAdapter : public regeocode::ApiAdapter {
public:
  std::string name() const override { return "dummy"; }
  regeocode::AddressResult
  parse_response(const std::string &response_body) const override {
    return {};
  }
};

/// Returns a TCP port that is currently unused (the probe server is closed
/// again, so connecting to it is refused).
quint16 unused_port() {
  QTcpServer probe;
  if (probe.listen(QHostAddress::LocalHost, 0))
    return probe.serverPort();
  return 1; // Fallback: port 1 is normally unused.
}
} // namespace

class TestRegeocodeCancel : public QObject {
  Q_OBJECT

private slots:
  void resolveQuotaPath_ac1_empty();
  void resolveQuotaPath_ac1_relative();
  void resolveQuotaPath_ac1_utf8();
  void resolveQuotaPath_ac2_absolute();
  void throttle_ac3_cancel();
  void httpGet_ac3_cancel();
};

void TestRegeocodeCancel::resolveQuotaPath_ac1_empty() {
  // lookup-robustness AC-1: an empty or missing quota-file resolves to
  // <base_dir>/quota_status.json.
  const std::filesystem::path base =
      std::filesystem::temp_directory_path() / "gallery-test-ac1";
  QCOMPARE(regeocode::resolve_quota_path("", base),
           base / "quota_status.json");
}

void TestRegeocodeCancel::resolveQuotaPath_ac1_relative() {
  // lookup-robustness AC-1: a relative quota-file resolves against the base
  // directory.
  const std::filesystem::path base =
      std::filesystem::temp_directory_path() / "gallery-test-ac1";
  QCOMPARE(regeocode::resolve_quota_path("my_quota.json", base),
           base / "my_quota.json");
}

void TestRegeocodeCancel::resolveQuotaPath_ac1_utf8() {
  // lookup-robustness AC-1: the quota-file comes from a UTF-8 INI and is
  // converted explicitly, so non-ASCII characters survive unchanged.
  const std::filesystem::path base =
      std::filesystem::temp_directory_path() / "gallery-test-ac1";
  QCOMPARE(regeocode::resolve_quota_path("quota_ä.json", base),
           base / std::u8string(u8"quota_ä.json"));
}

void TestRegeocodeCancel::resolveQuotaPath_ac2_absolute() {
  // lookup-robustness AC-2: an absolute quota-file is used unchanged.
  const std::filesystem::path base =
      std::filesystem::temp_directory_path() / "gallery-test-ac1";
  const std::filesystem::path absolute =
      std::filesystem::absolute("/tmp/gallery-quota.json");
  QCOMPARE(regeocode::resolve_quota_path(absolute.string(), base), absolute);
}

void TestRegeocodeCancel::throttle_ac3_cancel() {
  // lookup-robustness AC-3: cancelling ends the slowdown wait within 1 s and
  // is reported as a cancellation (regeocode::CancelledError), not as an
  // error.
  QTemporaryDir tmp;
  QVERIFY(tmp.isValid());

  regeocode::ApiConfig cfg;
  cfg.name = "testapi";
  cfg.type = "geocoding";
  // Points at an unused port: the first request fails quickly with a
  // connection error and reserves the throttle slot.
  cfg.uri_template = "http://127.0.0.1:" + std::to_string(unused_port()) +
                     "/?lat={{latitude}}&lon={{longitude}}&key={{apikey}}"
                     "&lang={{lang}}";
  cfg.api_key = "key";
  cfg.adapter = "dummy";
  cfg.timeout = 1;
  cfg.daily_limit = 0; // Unlimited: no quota file is written.
  cfg.slowdown = 3600; // One hour: the wait must be cancellable.

  std::unordered_map<std::string, regeocode::ApiConfig> configs;
  configs.emplace(cfg.name, cfg);
  std::vector<regeocode::ApiAdapterPtr> adapters;
  adapters.push_back(std::make_unique<DummyAdapter>());

  auto flag = std::make_shared<std::atomic<bool>>(false);
  regeocode::ReverseGeocoder geocoder(
      std::move(configs), std::move(adapters),
      std::make_unique<regeocode::HttpClient>(),
      tmp.filePath("quota.json").toStdString());
  geocoder.set_cancel_flag(flag);

  const regeocode::Coordinates coords{51.0, 7.0};

  // The first request of an API is not delayed; it fails because nothing
  // listens on the port. This reserves the throttle slot.
  bool first_failed = false;
  try {
    geocoder.reverse_geocode(coords, "testapi", "en");
  } catch (const std::exception &) {
    first_failed = true;
  }
  QVERIFY(first_failed);

  // The second request waits for the slowdown; cancelling must end the wait
  // within 1 s (AC-3) and must surface as CancelledError.
  auto future = std::async(std::launch::async, [&]() -> int {
    try {
      geocoder.reverse_geocode(coords, "testapi", "en");
      return 0; // Unexpected: the request completed.
    } catch (const regeocode::CancelledError &) {
      return 1; // Expected: cancellation.
    } catch (const std::exception &) {
      return 2; // Unexpected: an error was reported instead.
    }
  });

  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  const auto cancel_time = std::chrono::steady_clock::now();
  flag->store(true);

  QCOMPARE(future.wait_for(std::chrono::seconds(2)),
           std::future_status::ready);
  QCOMPARE(future.get(), 1);
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now() - cancel_time);
  QVERIFY2(elapsed < std::chrono::milliseconds(1000),
           "AC-3: cancelling must end the slowdown wait within 1 s");
}

void TestRegeocodeCancel::httpGet_ac3_cancel() {
  // lookup-robustness AC-3: cancelling ends a running HTTP request within
  // 2 s; the client throws regeocode::CancelledError instead of reporting an
  // error. The local server accepts connections but never answers.
  QTcpServer server;
  QVERIFY(server.listen(QHostAddress::LocalHost, 0));
  const quint16 port = server.serverPort();

  auto flag = std::make_shared<std::atomic<bool>>(false);
  regeocode::HttpClient client;
  client.set_cancel_flag(flag);

  const std::string url =
      "http://127.0.0.1:" + std::to_string(port) + "/";
  auto future = std::async(std::launch::async, [&]() -> int {
    try {
      client.get(url, 5);
      return 0; // Unexpected: the request completed.
    } catch (const regeocode::CancelledError &) {
      return 1; // Expected: cancellation.
    } catch (const std::exception &) {
      return 2; // Unexpected: an error was reported instead.
    }
  });

  // Accept the connection but never answer it; keep the connection open. The
  // cancel flag is set only once the server has accepted the connection, so
  // the measured time is the cancellation of a running request.
  QList<QTcpSocket *> held;
  const auto start = std::chrono::steady_clock::now();
  auto cancel_time = std::chrono::steady_clock::time_point::min();
  bool ready = false;
  while (!ready) {
    while (server.hasPendingConnections())
      held.append(server.nextPendingConnection());
    server.waitForNewConnection(5);

    const auto now = std::chrono::steady_clock::now();
    if (cancel_time == std::chrono::steady_clock::time_point::min() &&
        !held.isEmpty()) {
      cancel_time = now;
      flag->store(true, std::memory_order_relaxed);
    }
    ready = future.wait_for(std::chrono::milliseconds(5)) ==
            std::future_status::ready;
    if (now - start > std::chrono::seconds(10))
      break; // Safety net; the assertions below fail.
  }

  QVERIFY2(ready, "AC-3: the running request did not end after cancelling");
  QVERIFY2(!held.isEmpty(), "the test server never accepted a connection");
  QCOMPARE(future.get(), 1); // CancelledError, not an error.
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now() - cancel_time);
  QVERIFY2(elapsed < std::chrono::milliseconds(2000),
           "AC-3: cancelling must end the running request within 2 s");
}

QTEST_MAIN(TestRegeocodeCancel)
#include "test_regeocode_cancel.moc"