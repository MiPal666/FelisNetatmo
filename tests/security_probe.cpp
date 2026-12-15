// SPDX-License-Identifier: GPL-3.0-or-later
// Compile against the same Qt and Sailfish Secrets as the app.
// This deliberately uses the real internal helpers, not a second implementation.
#include "../src/netatmoclient.cpp"
#include <QCoreApplication>
#include <cstdio>

// Keep checks active even in release builds; no QtTest SDK module needed.
#define QVERIFY(expr) do { if (!(expr)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); return false; } } while (false)
#define QCOMPARE(actual, expected) QVERIFY((actual) == (expected))
#include <QTemporaryDir>

class FakeReply : public QNetworkReply
{
public:
    explicit FakeReply(QObject *parent = nullptr) : QNetworkReply(parent)
    {
        open(QIODevice::ReadOnly);
        setFinished(false);
    }
    void abort() override
    {
        aborted = true;
        setError(QNetworkReply::OperationCanceledError, QStringLiteral("aborted"));
        setFinished(true);
        emit finished();
    }
    qint64 bytesAvailable() const override
    {
        return buffered + QNetworkReply::bytesAvailable();
    }
    void declare(qint64 bytes)
    {
        setHeader(QNetworkRequest::ContentLengthHeader, bytes);
        emit metaDataChanged();
    }
    void deliver(qint64 bytes)
    {
        buffered = bytes;
        emit readyRead();
    }
    bool aborted = false;
protected:
    qint64 readData(char *, qint64) override { return -1; }
private:
    qint64 buffered = 0;
};

class SecurityProbe
{
public:
    bool requestPolicy()
    {
        for (const char *endpoint : {tokenUrl, stationsUrl, homeStatusUrl}) {
            QNetworkRequest request{QUrl(QString::fromLatin1(endpoint))};
            secureRequest(request);
            QCOMPARE(request.url().scheme(), QStringLiteral("https"));
            QCOMPARE(request.url().host(), QStringLiteral("api.netatmo.com"));
            QCOMPARE(request.attribute(QNetworkRequest::FollowRedirectsAttribute).toBool(), false);
            QCOMPARE(request.sslConfiguration().protocol(), QSsl::TlsV1_2OrLater);
            QCOMPARE(request.sslConfiguration().peerVerifyMode(), QSslSocket::VerifyPeer);
        }
        return true;
    }

    bool declaredSize()
    {
        FakeReply reply;
        guardReply(&reply, maxTokenResponse);
        QCOMPARE(reply.readBufferSize(), maxTokenResponse + 1);
        reply.declare(maxTokenResponse);
        QVERIFY(!reply.aborted);
        reply.declare(maxTokenResponse + 1);
        QVERIFY(reply.aborted);
        QVERIFY(reply.property("felisResponseTooLarge").toBool());
        return true;
    }

    bool streamedSize()
    {
        FakeReply reply;
        guardReply(&reply, maxReadingsResponse);
        reply.deliver(maxReadingsResponse);
        QVERIFY(!reply.aborted);
        reply.deliver(maxReadingsResponse + 1);
        QVERIFY(reply.aborted);
        QVERIFY(reply.property("felisResponseTooLarge").toBool());
        return true;
    }

    bool credentialValidation()
    {
        QVERIFY(validPayload(makePayload("id", "secret", "refresh", "", 0)));
        QVERIFY(validPayload(makePayload("id", "secret", "refresh", "token-._+/=", 2000000000)));
        QVERIFY(!validPayload(makePayload("", "secret", "refresh", "", 0)));
        QVERIFY(!validPayload(makePayload("id", "secret", "refresh", "token\r\nheader", 0)));
        QVERIFY(!validPayload(makePayload("id", "secret", "refresh", "a b", 0)));
        QVERIFY(!validPayload(makePayload("id", "secret", "refresh", "", -1)));
        QVERIFY(!validPayload(QByteArray(maxCredentialBytes + 1, 'x')));
        QVERIFY(!validPayload("not-json"));
        return true;
    }

    bool journalIdentifier()
    {
        const QString id = QUuid::createUuid().toString().mid(1, 36);
        QVERIFY(validSecretId(id));
        QVERIFY(!validSecretId(QStringLiteral("../other")));
        QVERIFY(!validSecretId(QStringLiteral("00000000-0000-0000-0000-000000000000")));
        return true;
    }

    bool localFileLimit()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.path() + QStringLiteral("/test.json");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write("{\"ok\":true}"), qint64(11));
        file.close();
        QVERIFY(fromFile(path).value(QStringLiteral("ok")).toBool());
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QVERIFY(file.resize(maxReadingsResponse + 1));
        file.close();
        QVERIFY(fromFile(path).isEmpty());
        return true;
    }
};

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    SecurityProbe probe;
    int passed = 0;
    int total = 0;
    const auto run = [&](const char *name, bool (SecurityProbe::*test)()) {
        ++total;
        const bool ok = (probe.*test)();
        if (ok) ++passed;
        std::printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    };
    run("requestPolicy", &SecurityProbe::requestPolicy);
    run("declaredSize", &SecurityProbe::declaredSize);
    run("streamedSize", &SecurityProbe::streamedSize);
    run("credentialValidation", &SecurityProbe::credentialValidation);
    run("journalIdentifier", &SecurityProbe::journalIdentifier);
    run("localFileLimit", &SecurityProbe::localFileLimit);
    std::printf("%d/%d passed\n", passed, total);
    return passed == total ? 0 : 1;
}
