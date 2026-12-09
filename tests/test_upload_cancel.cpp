/**
 * SPDX-FileComment: Tests for the upload cancellation (lookup-robustness)
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file test_upload_cancel.cpp
 * @brief Tests for the upload cancellation (AC-7).
 * @version 0.1.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert
 * @license MIT License
 */
#include <QtTest>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QSet>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryFile>

#include "UploadManager.hpp"

namespace {
/// Local test server for the upload cancellation tests: it accepts
/// connections and never answers, except that it answers POST /login with a
/// token JSON when answerLogin is set (needed to reach the upload state).
/// No internet access is required.
class LocalTestServer : public QTcpServer {
public:
  bool answerLogin{false};
  int uploadRequests{0}; ///< Number of POST /upload requests received.

protected:
  void incomingConnection(qintptr socketDescriptor) override {
    auto *socket = new QTcpSocket(this);
    if (!socket->setSocketDescriptor(socketDescriptor)) {
      socket->deleteLater();
      return;
    }
    connect(socket, &QTcpSocket::readyRead, this, [this, socket]() {
      m_buffers[socket].append(socket->readAll());
      if (m_buffers[socket].contains("POST /upload") &&
          !m_uploadCounted.contains(socket)) {
        m_uploadCounted.insert(socket);
        ++uploadRequests;
      }
      if (answerLogin && !m_loginAnswered &&
          m_buffers[socket].contains("POST /login")) {
        m_loginAnswered = true;
        answerLoginRequest(socket);
      }
      // Any other request (e.g. POST /upload) is never answered: the client
      // waits until it is cancelled.
    });
  }

private:
  void answerLoginRequest(QTcpSocket *socket) {
    const QByteArray body("{\"token\":\"test-token\","
                          "\"refreshToken\":\"test-refresh\"}");
    QByteArray response = "HTTP/1.1 200 OK\r\n"
                         "Content-Type: application/json\r\n"
                         "Content-Length: " +
                         QByteArray::number(body.size()) +
                         "\r\nConnection: close\r\n\r\n";
    response.append(body);
    socket->write(response);
    socket->flush();
  }

  QHash<QTcpSocket *, QByteArray> m_buffers;
  QSet<QTcpSocket *> m_uploadCounted;
  bool m_loginAnswered{false};
};
} // namespace

class TestUploadCancel : public QObject {
  Q_OBJECT

private slots:
  void cancelDuringLogin_ac7();
  void cancelDuringUpload_ac7();
  void cancelWhenIdle_ac7();
  void repeatedCancel_ac7();
  void cancelStopsQueue_ac7();
};

namespace {
/// Processes events for the given duration so that aborted network replies
/// are delivered.
void pumpEvents(int ms) {
  QElapsedTimer timer;
  timer.start();
  while (timer.elapsed() < ms)
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
}
} // namespace

void TestUploadCancel::cancelDuringLogin_ac7() {
  // lookup-robustness AC-7: cancelling during the login request aborts it;
  // the app reports the cancellation only - no error message, no token
  // refresh and no further file is sent.
  LocalTestServer server; // accepts connections, never answers
  QVERIFY(server.listen(QHostAddress::LocalHost, 0));

  UploadManager uploader;
  uploader.setServerUrl(
      QString("http://127.0.0.1:%1").arg(server.serverPort()));

  QSignalSpy cancelledSpy(&uploader, &UploadManager::cancelled);
  QSignalSpy loginFailedSpy(&uploader, &UploadManager::loginFailed);
  QSignalSpy loginSuccessfulSpy(&uploader, &UploadManager::loginSuccessful);
  QSignalSpy allFinishedSpy(&uploader, &UploadManager::allFinished);
  QSignalSpy fileUploadedSpy(&uploader, &UploadManager::fileUploaded);

  uploader.login("user", "pass"); // The request hangs: no answer comes.
  uploader.cancel();
  pumpEvents(500);

  QCOMPARE(cancelledSpy.count(), 1);
  QCOMPARE(loginFailedSpy.count(), 0);
  QCOMPARE(loginSuccessfulSpy.count(), 0);
  QCOMPARE(allFinishedSpy.count(), 0);
  QCOMPARE(fileUploadedSpy.count(), 0);
}

void TestUploadCancel::cancelDuringUpload_ac7() {
  // lookup-robustness AC-7: cancelling during the upload aborts the running
  // request; no further file is sent and neither a token refresh nor an
  // error message is triggered.
  LocalTestServer server;
  server.answerLogin = true; // answers /login, never answers /upload
  QVERIFY(server.listen(QHostAddress::LocalHost, 0));

  UploadManager uploader;
  uploader.setServerUrl(
      QString("http://127.0.0.1:%1").arg(server.serverPort()));

  QSignalSpy cancelledSpy(&uploader, &UploadManager::cancelled);
  QSignalSpy loginFailedSpy(&uploader, &UploadManager::loginFailed);
  QSignalSpy allFinishedSpy(&uploader, &UploadManager::allFinished);
  QSignalSpy fileUploadedSpy(&uploader, &UploadManager::fileUploaded);
  QSignalSpy uploadProgressSpy(&uploader, &UploadManager::uploadProgress);

  // A dummy file to upload; kept open so that it exists for the whole test.
  QTemporaryFile file;
  QVERIFY(file.open());
  file.write("dummy content for the upload test");
  file.flush();

  bool loggedIn = false;
  connect(&uploader, &UploadManager::loginSuccessful, [&]() { loggedIn = true; });

  uploader.login("user", "pass");
  QTRY_VERIFY_WITH_TIMEOUT(loggedIn, 5000);

  uploader.uploadFiles({file.fileName()}, "/target");
  QCOMPARE(uploadProgressSpy.count(), 1); // The first file is being sent.

  uploader.cancel();
  pumpEvents(500);

  QCOMPARE(cancelledSpy.count(), 1);
  QCOMPARE(fileUploadedSpy.count(), 0);
  QCOMPARE(allFinishedSpy.count(), 0);
  QCOMPARE(loginFailedSpy.count(), 0);
}

void TestUploadCancel::cancelWhenIdle_ac7() {
  // lookup-robustness AC-7: cancelling with nothing in flight reports no
  // cancellation and does not emit any signal.
  UploadManager uploader;
  QSignalSpy cancelledSpy(&uploader, &UploadManager::cancelled);

  uploader.cancel();
  pumpEvents(50);

  QCOMPARE(cancelledSpy.count(), 0);
}

void TestUploadCancel::repeatedCancel_ac7() {
  // lookup-robustness AC-7: a repeated cancel while nothing is left to abort
  // only reports the cancellation once.
  LocalTestServer server; // accepts connections, never answers
  QVERIFY(server.listen(QHostAddress::LocalHost, 0));

  UploadManager uploader;
  uploader.setServerUrl(
      QString("http://127.0.0.1:%1").arg(server.serverPort()));

  QSignalSpy cancelledSpy(&uploader, &UploadManager::cancelled);

  uploader.login("user", "pass"); // The request hangs: no answer comes.
  uploader.cancel();
  uploader.cancel(); // Nothing left to cancel.
  pumpEvents(100);

  QCOMPARE(cancelledSpy.count(), 1);
}

void TestUploadCancel::cancelStopsQueue_ac7() {
  // lookup-robustness AC-7: after cancelling during the first upload no
  // second file from the queue is sent.
  LocalTestServer server;
  server.answerLogin = true; // answers /login, never answers /upload
  QVERIFY(server.listen(QHostAddress::LocalHost, 0));

  UploadManager uploader;
  uploader.setServerUrl(
      QString("http://127.0.0.1:%1").arg(server.serverPort()));

  QSignalSpy cancelledSpy(&uploader, &UploadManager::cancelled);
  QSignalSpy fileUploadedSpy(&uploader, &UploadManager::fileUploaded);
  QSignalSpy allFinishedSpy(&uploader, &UploadManager::allFinished);

  QTemporaryFile first;
  QVERIFY(first.open());
  first.write("first dummy content");
  first.flush();
  QTemporaryFile second;
  QVERIFY(second.open());
  second.write("second dummy content");
  second.flush();

  bool loggedIn = false;
  connect(&uploader, &UploadManager::loginSuccessful, [&]() { loggedIn = true; });

  uploader.login("user", "pass");
  QTRY_VERIFY_WITH_TIMEOUT(loggedIn, 5000);

  uploader.uploadFiles({first.fileName(), second.fileName()}, "/target");
  QTRY_COMPARE_WITH_TIMEOUT(server.uploadRequests, 1, 5000);

  uploader.cancel();
  pumpEvents(500);

  QCOMPARE(cancelledSpy.count(), 1);
  QCOMPARE(server.uploadRequests, 1); // No second request after cancelling.
  QCOMPARE(fileUploadedSpy.count(), 0);
  QCOMPARE(allFinishedSpy.count(), 0);
}

QTEST_MAIN(TestUploadCancel)
#include "test_upload_cancel.moc"