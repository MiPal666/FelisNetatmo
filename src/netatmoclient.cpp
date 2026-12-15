#include "netatmoclient.h"

#include <QDateTime>
#include <QtGlobal>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLocale>
#include <QNetworkReply>
#include <QTimer>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QSslConfiguration>
#include <QSslSocket>
#include <QStandardPaths>
#include <QUrlQuery>

namespace {
const char *tokenUrl = "https://api.netatmo.com/oauth2/token";
const char *stationsUrl = "https://api.netatmo.com/api/getstationsdata";
const char *homeStatusUrl = "https://api.netatmo.com/api/homestatus";

// These three fixed API endpoints never need to redirect. Refuse all 3xx
// instead of allowing an OAuth POST or Authorization header to be replayed.
void secureRequest(QNetworkRequest &request)
{
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::ManualRedirectPolicy);
    QSslConfiguration tls = request.sslConfiguration();
    tls.setProtocol(QSsl::TlsV1_2OrLater);
    tls.setPeerVerifyMode(QSslSocket::VerifyPeer);
    request.setSslConfiguration(tls);
}

// Guard against endless network waits (e.g. disconnected Wi-Fi / broken DNS).
// The aborted reply follows the normal error path; no new request overlaps it.
constexpr qint64 maxTokenResponse = 64 * 1024;
constexpr qint64 maxReadingsResponse = 2 * 1024 * 1024;

void guardReply(QNetworkReply *reply, qint64 limit)
{
    // Bound the decoded body even for chunked responses or a false/missing
    // Content-Length. One extra byte distinguishes an exact-limit response.
    reply->setReadBufferSize(limit + 1);
    auto checkSize = [reply, limit]() {
        bool ok = false;
        const qint64 declared = reply->header(QNetworkRequest::ContentLengthHeader).toLongLong(&ok);
        if ((ok && declared > limit) || reply->bytesAvailable() > limit) {
            reply->setProperty("felisResponseTooLarge", true);
            if (reply->isRunning())
                reply->abort();
        }
    };
    QObject::connect(reply, &QNetworkReply::metaDataChanged, reply, checkSize);
    QObject::connect(reply, &QNetworkReply::readyRead, reply, checkSize);

    QTimer::singleShot(20000, reply, [reply]() {
        if (reply->isRunning())
            reply->abort();
    });
}

// A successful HTTP 200 can still contain an incomplete or nonsensical payload.
// Validate both modules BEFORE changing the visible readings or cache.
bool validNumber(const QVariantMap &values, const QString &key,
                 double minimum, double maximum)
{
    const QVariant value = values.value(key);
    if (!value.isValid() || value.isNull())
        return false;
    bool ok = false;
    const double number = value.toDouble(&ok);
    return ok && qIsFinite(number) && number >= minimum && number <= maximum;
}

bool validTimestamp(const QVariantMap &values, const QString &key)
{
    bool ok = false;
    const qint64 timestamp = values.value(key).toLongLong(&ok);
    // Tolerate older measurements when a module updates slowly, but do not
    // accept zero, pre-2020 or implausibly future-dated timestamps.
    return ok && timestamp >= 1577836800LL
            && timestamp <= QDateTime::currentMSecsSinceEpoch() / 1000 + 600;
}

bool validIndoor(const QVariantMap &values, bool homeStatus)
{
    return validNumber(values, homeStatus ? QStringLiteral("temperature") : QStringLiteral("Temperature"), -50, 70)
            && validNumber(values, homeStatus ? QStringLiteral("humidity") : QStringLiteral("Humidity"), 0, 100)
            && validNumber(values, homeStatus ? QStringLiteral("co2") : QStringLiteral("CO2"), 0, 100000)
            && validNumber(values, homeStatus ? QStringLiteral("noise") : QStringLiteral("Noise"), 0, 180)
            && validNumber(values, homeStatus ? QStringLiteral("pressure") : QStringLiteral("Pressure"), 300, 1200)
            && validTimestamp(values, homeStatus ? QStringLiteral("ts") : QStringLiteral("time_utc"));
}

bool validOutdoor(const QVariantMap &values, bool homeStatus)
{
    return validNumber(values, homeStatus ? QStringLiteral("temperature") : QStringLiteral("Temperature"), -70, 70)
            && validNumber(values, homeStatus ? QStringLiteral("humidity") : QStringLiteral("Humidity"), 0, 100)
            && validTimestamp(values, homeStatus ? QStringLiteral("ts") : QStringLiteral("time_utc"));
}

QVariantMap fromFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QVariantMap();
    QJsonParseError error;
    if (file.size() > maxReadingsResponse)
        return QVariantMap();
    const QByteArray bytes = file.read(maxReadingsResponse + 1);
    if (bytes.size() > maxReadingsResponse || !file.atEnd())
        return QVariantMap();
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &error);
    return error.error == QJsonParseError::NoError && doc.isObject()
            ? doc.object().toVariantMap() : QVariantMap();
}
}

NetatmoClient::NetatmoClient(QObject *parent) : QObject(parent)
{
    readSettings();
    loadCache();
    // Periodic fetching is active only while this application process lives.
    // The cover shares the client data and updates after successful requests.
    m_refreshTimer.setInterval(m_refreshIntervalMinutes * 60 * 1000);
    m_refreshTimer.setSingleShot(false);
    connect(&m_refreshTimer, &QTimer::timeout,
            this, &NetatmoClient::refreshIfStale);
    if (configured())
        m_refreshTimer.start();
}

QString NetatmoClient::indoorApiSource() const
{
    if (m_indoor.isEmpty())
        return QString();
    const QString src = m_indoor.value(QStringLiteral("api")).toString();
    // Before v0.1.0-7, cached readings were always loaded from GST.
    return src.isEmpty() ? QStringLiteral("GST") : src;
}

QString NetatmoClient::outdoorApiSource() const
{
    if (m_outdoor.isEmpty())
        return QString();
    const QString src = m_outdoor.value(QStringLiteral("api")).toString();
    return src.isEmpty() ? QStringLiteral("GST") : src;
}

bool NetatmoClient::configured() const
{
    return !m_clientId.isEmpty() && !m_clientSecret.isEmpty()
            && !m_refreshToken.isEmpty();
}

QString NetatmoClient::configDir() const
{
    // ~/.config/harbour-felisnetatmo, not an app installation directory.
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
            + QStringLiteral("/cz.mipal/harbour-felisnetatmo");
}

bool NetatmoClient::writeJson(const QString &filename, const QVariantMap &data)
{
    QDir dir;
    const QString path = configDir();
    if (!dir.mkpath(path))
        return false;
    // Tokens are not encrypted; restrict file and directory access to the user.
    if (!QFile(path).setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                    | QFileDevice::ExeOwner))
        return false;
    QSaveFile file(path + QLatin1Char('/') + filename);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    if (!file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner)) {
        file.cancelWriting();
        return false;
    }
    if (file.write(QJsonDocument(QJsonObject::fromVariantMap(data))
                   .toJson(QJsonDocument::Compact)) < 0) {
        file.cancelWriting();
        return false;
    }
    if (!file.commit())
        return false;
    return QFile(path + QLatin1Char('/') + filename)
            .setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

void NetatmoClient::readSettings()
{
    const QVariantMap conf = fromFile(configDir() + QStringLiteral("/credentials.json"));
    m_clientId = conf.value(QStringLiteral("client_id")).toString();
    m_clientSecret = conf.value(QStringLiteral("client_secret")).toString();
    m_refreshToken = conf.value(QStringLiteral("refresh_token")).toString();
    m_accessToken = conf.value(QStringLiteral("access_token")).toString();
    m_accessExpires = conf.value(QStringLiteral("expires_at")).toLongLong();
    const QVariantMap preferences = fromFile(configDir() + QStringLiteral("/preferences.json"));
    // No preference yet, or a legacy/invalid zero: use the agreed 5 minutes.
    // Only explicit user choices from 1 to 60 are accepted.
    const int storedInterval = preferences.value(
            QStringLiteral("refresh_interval_minutes"), 5).toInt();
    m_refreshIntervalMinutes = (storedInterval >= 1 && storedInterval <= 60)
            ? storedInterval : 5;
}

bool NetatmoClient::persistTokens()
{
    QVariantMap data;
    data.insert(QStringLiteral("client_id"), m_clientId);
    data.insert(QStringLiteral("client_secret"), m_clientSecret);
    data.insert(QStringLiteral("refresh_token"), m_refreshToken);
    data.insert(QStringLiteral("access_token"), m_accessToken);
    data.insert(QStringLiteral("expires_at"), m_accessExpires);
    return writeJson(QStringLiteral("credentials.json"), data);
}

void NetatmoClient::loadCache()
{
    const QVariantMap cache = fromFile(configDir() + QStringLiteral("/readings.json"));
    m_homeId = cache.value(QStringLiteral("home_id")).toString();
    m_indoor = cache.value(QStringLiteral("indoor")).toMap();
    m_outdoor = cache.value(QStringLiteral("outdoor")).toMap();
    // v0.1.0-6 and older used only getstationsdata.
    if (!m_indoor.isEmpty() && !m_indoor.contains(QStringLiteral("api")))
        m_indoor.insert(QStringLiteral("api"), QStringLiteral("GST"));
    if (!m_outdoor.isEmpty() && !m_outdoor.contains(QStringLiteral("api")))
        m_outdoor.insert(QStringLiteral("api"), QStringLiteral("GST"));
    if (!m_indoor.isEmpty() || !m_outdoor.isEmpty())
        emit readingsChanged();
}

void NetatmoClient::saveCache()
{
    QVariantMap cache;
    cache.insert(QStringLiteral("home_id"), m_homeId);
    cache.insert(QStringLiteral("indoor"), m_indoor);
    cache.insert(QStringLiteral("outdoor"), m_outdoor);
    writeJson(QStringLiteral("readings.json"), cache);
}

void NetatmoClient::setBusy(bool value)
{
    if (m_busy == value)
        return;
    m_busy = value;
    emit busyChanged();
}

void NetatmoClient::setError(const QString &value)
{
    if (m_error == value)
        return;
    m_error = value;
    emit errorChanged();
}

void NetatmoClient::setRequestStatus(const QString &value)
{
    if (m_requestStatus == value)
        return;
    m_requestStatus = value;
    emit requestStatusChanged();
}

void NetatmoClient::setUpdateFailed(bool failed)
{
    if (m_updateFailed == failed)
        return;
    m_updateFailed = failed;
    emit updateStateChanged();
}

void NetatmoClient::saveCredentials(const QString &id, const QString &secret,
                                    const QString &refreshToken)
{
    if (m_busy)
        return;
    if (id.trimmed().isEmpty() || secret.trimmed().isEmpty()
            || refreshToken.trimmed().isEmpty()) {
        setError(tr("Enter the Client ID, Client Secret and Refresh Token."));
        return;
    }
    m_clientId = id.trimmed();
    m_clientSecret = secret.trimmed();
    m_refreshToken = refreshToken.trimmed();
    m_accessToken.clear();
    m_accessExpires = 0;
    if (!persistTokens()) {
        setError(tr("Could not save credentials securely."));
        return;
    }
    // Never keep a cached home ID when the account credentials change.
    m_homeId.clear();
    m_bootstrapIndoor.clear();
    m_bootstrapOutdoor.clear();
    setUpdateFailed(false);
    m_indoor.clear();
    m_outdoor.clear();
    saveCache();
    emit readingsChanged();
    if (m_demo)
        setDemoMode(false);
    emit configuredChanged();
    refresh();
}

bool NetatmoClient::setRefreshIntervalMinutes(int minutes)
{
    // The refresh interval is intentionally independent of OAuth credentials.
    minutes = qBound(1, minutes, 60);
    if (minutes == m_refreshIntervalMinutes)
        return true;

    QVariantMap preferences;
    preferences.insert(QStringLiteral("refresh_interval_minutes"), minutes);
    if (!writeJson(QStringLiteral("preferences.json"), preferences)) {
        setError(tr("Could not save the refresh interval."));
        return false;
    }

    m_refreshIntervalMinutes = minutes;
    m_refreshTimer.setInterval(m_refreshIntervalMinutes * 60 * 1000);
    emit refreshIntervalChanged();
    // Restart the countdown immediately with the new interval. If the last
    // request is already older than the new interval, fetch without waiting.
    if (configured() && !m_demo) {
        if (!m_refreshTimer.isActive())
            m_refreshTimer.start();
        refreshIfStale();
    }
    return true;
}

void NetatmoClient::clearCredentials()
{
    if (m_busy)
        return;
    m_homeId.clear();
    m_bootstrapIndoor.clear();
    m_bootstrapOutdoor.clear();
    m_clientId.clear();
    m_clientSecret.clear();
    m_refreshToken.clear();
    m_refreshTimer.stop();
    m_lastRefreshAttemptMs = 0;
    setUpdateFailed(false);
    m_hsFailureCause.clear();
    setRequestStatus(QString());
    m_accessToken.clear();
    m_accessExpires = 0;
    QFile::remove(configDir() + QStringLiteral("/credentials.json"));
    QFile::remove(configDir() + QStringLiteral("/readings.json"));
    m_indoor.clear();
    m_outdoor.clear();
    emit configuredChanged();
    emit readingsChanged();
    setError(QString());
}

void NetatmoClient::setDemoMode(bool enabled)
{
    // Do not allow sample measurements to replace configured account data,
    // even if a future UI accidentally calls this method.
    if (m_busy || enabled == m_demo || (enabled && configured()))
        return;
    m_demo = enabled;
    setUpdateFailed(false);
    emit demoModeChanged();
    setError(QString());
    if (enabled) {
        m_refreshTimer.stop();
        // Demo readings use the device locale (e.g. 22.5 or 22,5 °C).
        const QString inTemp = QLocale().toString(22.5, 'f', 1) + QStringLiteral(" °C");
        const QString outTemp = QLocale().toString(13.8, 'f', 1) + QStringLiteral(" °C");
        const QString inPressure = QLocale().toString(1015.4, 'f', 1) + QStringLiteral(" hPa");
        m_indoor = {{"name", tr("Indoors")}, {"temperature", inTemp},
                    {"humidity", "46 %"}, {"co2", "740 ppm"}, {"co2_ppm", 740},
                    {"noise", "39 dB"}, {"pressure", inPressure},
                    {"updated", tr("Demo data")}, {"online", true}};
        m_outdoor = {{"name", tr("Outdoors")}, {"temperature", outTemp},
                     {"humidity", "72 %"}, {"battery", "87 %"},
                     {"updated", tr("Demo data")}, {"online", true}};
        emit readingsChanged();
    } else {
        m_indoor.clear();
        m_outdoor.clear();
        loadCache();
        emit readingsChanged();
        if (configured())
            refresh();
    }
}

void NetatmoClient::refresh()
{
    if (m_busy || m_demo)
        return;
    if (!configured()) {
        setError(tr("Enter your credentials in Settings first."));
        return;
    }
    // Restart the countdown after manual refresh, avoiding back-to-back requests.
    m_lastRefreshAttemptMs = QDateTime::currentMSecsSinceEpoch();
    m_bootstrapIndoor.clear();
    m_bootstrapOutdoor.clear();
    m_hsFailureCause.clear();
    setUpdateFailed(false); // do not report failure while a retry is pending
    setRequestStatus(tr("Connecting to Netatmo..."));
    m_refreshTimer.start();
    setError(QString());
    setBusy(true);
    m_retriedAuth = false;
    if (!m_accessToken.isEmpty()
            && m_accessExpires > (QDateTime::currentMSecsSinceEpoch() / 1000) + 60)
        requestReadings();
    else
        requestToken();
}

void NetatmoClient::refreshIfStale()
{
    if (m_busy || m_demo || !configured())
        return;
    if (m_lastRefreshAttemptMs == 0
            || QDateTime::currentMSecsSinceEpoch() - m_lastRefreshAttemptMs
               >= qint64(m_refreshIntervalMinutes) * 60 * 1000)
        refresh();
}

void NetatmoClient::finishWithError(const QString &message)
{
    // All total update failures share one user-visible warning. Detailed cause
    // stays in the diagnostic log, without credentials or station IDs.
    qWarning() << "Felis Netatmo: update failed:" << message;
    setRequestStatus(QString());
    setBusy(false);
    setError(message);
    setUpdateFailed(true);
}

void NetatmoClient::requestToken()
{
    setRequestStatus(tr("Refreshing access token..."));
    QNetworkRequest request(QUrl(QString::fromLatin1(tokenUrl)));
    secureRequest(request);
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded"));
    QUrlQuery form;
    form.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("refresh_token"));
    form.addQueryItem(QStringLiteral("client_id"), m_clientId);
    form.addQueryItem(QStringLiteral("client_secret"), m_clientSecret);
    form.addQueryItem(QStringLiteral("refresh_token"), m_refreshToken);
    QNetworkReply *reply = m_network.post(request, form.query(QUrl::FullyEncoded).toUtf8());
    guardReply(reply, maxTokenResponse);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const qint64 limit = maxTokenResponse;
        const bool oversized = reply->property("felisResponseTooLarge").toBool()
                || reply->bytesAvailable() > limit;
        if (oversized) {
            reply->deleteLater();
            finishWithError(tr("Netatmo response exceeded the size limit."));
            return;
        }
        const QByteArray bytes = reply->read(limit + 1);
        const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QNetworkReply::NetworkError error = reply->error();
        reply->deleteLater();
        if (http >= 300 && http < 400) {
            finishWithError(tr("Unexpected Netatmo HTTP redirect."));
            return;
        }
        if (error == QNetworkReply::SslHandshakeFailedError) {
            finishWithError(tr("Netatmo TLS verification failed."));
            return;
        }
        if (error != QNetworkReply::NoError || http != 200) {
            qWarning() << "Felis Netatmo: OAuth HTTP" << http << "network error" << int(error);
            finishWithError(tr("Netatmo authentication failed (HTTP %1). Check the token and connection.").arg(http));
            return;
        }
        const QVariantMap data = QJsonDocument::fromJson(bytes).object().toVariantMap();
        const QString newAccess = data.value(QStringLiteral("access_token")).toString();
        const QString newRefresh = data.value(QStringLiteral("refresh_token")).toString();
        if (newAccess.isEmpty() || newRefresh.isEmpty()) {
            finishWithError(tr("Netatmo did not return valid tokens."));
            return;
        }
        // A new refresh token can invalidate the old one. Persist it before
        // issuing any further API request.
        m_accessToken = newAccess;
        m_refreshToken = newRefresh;
        const qint64 ttl = data.value(QStringLiteral("expires_in"), 10800).toLongLong();
        m_accessExpires = (QDateTime::currentMSecsSinceEpoch() / 1000) + qMax<qint64>(0, ttl - 60);
        if (!persistTokens()) {
            finishWithError(tr("Could not save the rotated refresh token. Stopping to avoid losing access."));
            return;
        }
        requestReadings();
    });
}

void NetatmoClient::requestReadings()
{
    // An existing installation has no saved home_id. Discover it once via
    // getstationsdata, then prefer homestatus for subsequent refreshes.
    if (m_homeId.isEmpty())
        requestStationsData(true);
    else
        requestHomeStatus();
}

void NetatmoClient::requestHomeStatus()
{
    setRequestStatus(tr("Loading live measurements (HS)..."));
    qInfo() << "Felis Netatmo: request HS";
    QUrl url(QString::fromLatin1(homeStatusUrl));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("home_id"), m_homeId);
    url.setQuery(query);
    QNetworkRequest request(url);
    secureRequest(request);
    request.setRawHeader("Authorization", "Bearer " + m_accessToken.toUtf8());
    QNetworkReply *reply = m_network.get(request);
    guardReply(reply, maxReadingsResponse);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const qint64 limit = maxReadingsResponse;
        const bool oversized = reply->property("felisResponseTooLarge").toBool()
                || reply->bytesAvailable() > limit;
        if (oversized) {
            reply->deleteLater();
            finishWithError(tr("Netatmo response exceeded the size limit."));
            return;
        }
        const QByteArray bytes = reply->read(limit + 1);
        const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QNetworkReply::NetworkError error = reply->error();
        reply->deleteLater();
        if (http >= 300 && http < 400) {
            finishWithError(tr("Unexpected Netatmo HTTP redirect."));
            return;
        }
        if (error == QNetworkReply::SslHandshakeFailedError) {
            finishWithError(tr("Netatmo TLS verification failed."));
            return;
        }
        if (http == 401) {
            if (!m_retriedAuth) {
                m_retriedAuth = true;
                m_accessToken.clear();
                requestToken();
            } else {
                finishWithError(tr("Netatmo authentication failed (HTTP %1). Check the token and connection.").arg(http));
            }
            return;
        }
        // Do not issue an extra fallback request after hitting a rate limit.
        if (http == 429) {
            finishWithError(tr("Netatmo API rate limit reached. Previous values were kept."));
            return;
        }
        QVariantMap indoor;
        QVariantMap outdoor;
        const bool parsed = http == 200 && error == QNetworkReply::NoError
                && parseHomeStatus(bytes, indoor, outdoor);
        if (parsed) {
            qInfo() << "Felis Netatmo: HS succeeded";
            publishReadings(indoor, outdoor);
            return;
        }
        // Never log access/refresh tokens or home/module identifiers.
        qWarning() << "Felis Netatmo: HS failed; HTTP" << http
                   << "network error" << int(error) << "parse ok" << parsed;
        m_hsFailureCause = tr("HS failed (HTTP %1); GST fallback").arg(http);
        setRequestStatus(m_hsFailureCause);
        useFallbackOrFetch();
    });
}

void NetatmoClient::useFallbackOrFetch()
{
    // During the very first request we already downloaded the GST response
    // in order to discover home_id. Reuse it rather than making another call.
    if (!m_bootstrapIndoor.isEmpty() && !m_bootstrapOutdoor.isEmpty()) {
        publishReadings(m_bootstrapIndoor, m_bootstrapOutdoor);
        return;
    }
    requestStationsData(false);
}

void NetatmoClient::requestStationsData(bool forDiscovery)
{
    if (forDiscovery)
        setRequestStatus(tr("Discovering home via GST..."));
    else
        setRequestStatus(m_hsFailureCause.isEmpty() ? tr("Loading GST...") : m_hsFailureCause);
    qInfo() << "Felis Netatmo: request GST; discovery" << forDiscovery;
    QNetworkRequest request(QUrl(QString::fromLatin1(stationsUrl)));
    secureRequest(request);
    request.setRawHeader("Authorization", "Bearer " + m_accessToken.toUtf8());
    QNetworkReply *reply = m_network.get(request);
    guardReply(reply, maxReadingsResponse);
    connect(reply, &QNetworkReply::finished, this, [this, reply, forDiscovery]() {
        const qint64 limit = maxReadingsResponse;
        const bool oversized = reply->property("felisResponseTooLarge").toBool()
                || reply->bytesAvailable() > limit;
        if (oversized) {
            reply->deleteLater();
            finishWithError(tr("Netatmo response exceeded the size limit."));
            return;
        }
        const QByteArray bytes = reply->read(limit + 1);
        const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QNetworkReply::NetworkError error = reply->error();
        reply->deleteLater();
        if (http >= 300 && http < 400) {
            finishWithError(tr("Unexpected Netatmo HTTP redirect."));
            return;
        }
        if (error == QNetworkReply::SslHandshakeFailedError) {
            finishWithError(tr("Netatmo TLS verification failed."));
            return;
        }
        if (http == 401) {
            if (!m_retriedAuth) {
                m_retriedAuth = true;
                m_accessToken.clear();
                requestToken();
            } else {
                finishWithError(tr("Netatmo authentication failed (HTTP %1). Check the token and connection.").arg(http));
            }
            return;
        }
        if (http != 200 || error != QNetworkReply::NoError) {
            qWarning() << "Felis Netatmo: GST HTTP" << http << "network error" << int(error);
            finishWithError(tr("Loading measurements failed (HTTP %1). Previous values were kept.").arg(http));
            return;
        }
        QVariantMap indoor;
        QVariantMap outdoor;
        QString discoveredHomeId;
        if (!parseStations(bytes, indoor, outdoor, discoveredHomeId)) {
            qWarning() << "Felis Netatmo: GST parser rejected HTTP 200 response";
            finishWithError(tr("Netatmo returned invalid or incomplete station data."));
            return;
        }
        if (!discoveredHomeId.isEmpty())
            m_homeId = discoveredHomeId;
        if (forDiscovery && !m_homeId.isEmpty()) {
            m_bootstrapIndoor = indoor;
            m_bootstrapOutdoor = outdoor;
            requestHomeStatus();
        } else {
            if (forDiscovery && m_homeId.isEmpty()) {
                m_hsFailureCause = tr("Home ID unavailable; GST only");
                qWarning() << "Felis Netatmo: discovery succeeded, but home ID missing";
            }
            publishReadings(indoor, outdoor);
        }
    });
}

QString NetatmoClient::reading(const QVariantMap &data, const QString &field,
                               int decimals, const QString &unit)
{
    const QVariant value = data.value(field);
    if (!value.isValid() || value.isNull())
        return QStringLiteral("—");
    bool ok = false;
    const double number = value.toDouble(&ok);
    if (!ok)
        return QStringLiteral("—");
    return QLocale().toString(number, 'f', decimals) + QStringLiteral(" ") + unit;
}

QString NetatmoClient::measurementTime(const QVariantMap &data, const QString &key)
{
    const qint64 measured = data.value(key).toLongLong();
    return measured > 0
        ? QDateTime::fromMSecsSinceEpoch(measured * 1000).toLocalTime()
            .toString(QStringLiteral("dd.MM. HH:mm:ss"))
        : tr("Reading unavailable");
}

QVariantMap NetatmoClient::normalise(const QVariantMap &dashboard,
                                    const QVariantMap &device, bool isOutdoor)
{
    QVariantMap output;
    output.insert(QStringLiteral("name"), device.value(QStringLiteral("module_name"),
                              isOutdoor ? tr("Outdoors") : tr("Indoors")).toString());
    const bool reachable = device.value(QStringLiteral("reachable"), true).toBool();
    output.insert(QStringLiteral("online"), reachable && !dashboard.isEmpty());
    output.insert(QStringLiteral("temperature"), reading(dashboard, QStringLiteral("Temperature"), 1, QStringLiteral("°C")));
    output.insert(QStringLiteral("humidity"), reading(dashboard, QStringLiteral("Humidity"), 0, QStringLiteral("%")));
    output.insert(QStringLiteral("co2"), reading(dashboard, QStringLiteral("CO2"), 0, QStringLiteral("ppm")));
    if (dashboard.contains(QStringLiteral("CO2")))
        output.insert(QStringLiteral("co2_ppm"), dashboard.value(QStringLiteral("CO2")).toDouble());
    output.insert(QStringLiteral("noise"), reading(dashboard, QStringLiteral("Noise"), 0, QStringLiteral("dB")));
    output.insert(QStringLiteral("pressure"), reading(dashboard, QStringLiteral("Pressure"), 1, QStringLiteral("hPa")));
    output.insert(QStringLiteral("battery"), reading(device, QStringLiteral("battery_percent"), 0, QStringLiteral("%")));
    output.insert(QStringLiteral("updated"), measurementTime(dashboard, QStringLiteral("time_utc")));
    output.insert(QStringLiteral("api"), QStringLiteral("GST"));
    return output;
}

bool NetatmoClient::parseStations(const QByteArray &bytes, QVariantMap &indoor,
                                  QVariantMap &outdoor, QString &homeId)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    const QVariantMap result = doc.object().toVariantMap();
    if (result.contains(QStringLiteral("status"))
            && result.value(QStringLiteral("status")).toString() != QStringLiteral("ok"))
        return false;
    const QVariantList devices = result.value(QStringLiteral("body")).toMap()
            .value(QStringLiteral("devices")).toList();
    if (devices.isEmpty())
        return false;
    const QVariantMap station = devices.first().toMap();
    const QVariantMap mainData = station.value(QStringLiteral("dashboard_data")).toMap();
    if (!validIndoor(mainData, false))
        return false;
    const QVariantList modules = station.value(QStringLiteral("modules")).toList();
    QVariantMap outsideDevice;
    for (const QVariant &v : modules) {
        const QVariantMap module = v.toMap();
        if (module.value(QStringLiteral("type")).toString() == QStringLiteral("NAModule1")) {
            outsideDevice = module;
            break;
        }
    }
    const QVariantMap outsideData = outsideDevice.value(QStringLiteral("dashboard_data")).toMap();
    if (outsideDevice.isEmpty() || !validOutdoor(outsideData, false))
        return false;
    indoor = normalise(mainData, station, false);
    outdoor = normalise(outsideData, outsideDevice, true);
    homeId = station.value(QStringLiteral("home_id")).toString();
    return true;
}

bool NetatmoClient::parseHomeStatus(const QByteArray &bytes, QVariantMap &indoor,
                                    QVariantMap &outdoor)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    const QVariantMap result = doc.object().toVariantMap();
    if (result.value(QStringLiteral("status")).toString() != QStringLiteral("ok"))
        return false;
    const QVariantList modules = result.value(QStringLiteral("body")).toMap()
            .value(QStringLiteral("home")).toMap()
            .value(QStringLiteral("modules")).toList();
    if (modules.isEmpty())
        return false;
    QVariantMap mainModule;
    QVariantMap outdoorModule;
    for (const QVariant &v : modules) {
        const QVariantMap module = v.toMap();
        const QString type = module.value(QStringLiteral("type")).toString();
        if (type == QStringLiteral("NAMain") && mainModule.isEmpty())
            mainModule = module;
        else if (type == QStringLiteral("NAModule1") && outdoorModule.isEmpty())
            outdoorModule = module;
    }
    // Do not relabel incomplete or wrong-house responses as fresh readings.
    if (mainModule.isEmpty() || outdoorModule.isEmpty()
            || !validIndoor(mainModule, true)
            || !validOutdoor(outdoorModule, true))
        return false;

    indoor.insert(QStringLiteral("name"), tr("Indoors"));
    indoor.insert(QStringLiteral("online"), true);
    indoor.insert(QStringLiteral("temperature"), reading(mainModule, QStringLiteral("temperature"), 1, QStringLiteral("°C")));
    indoor.insert(QStringLiteral("humidity"), reading(mainModule, QStringLiteral("humidity"), 0, QStringLiteral("%")));
    indoor.insert(QStringLiteral("co2"), reading(mainModule, QStringLiteral("co2"), 0, QStringLiteral("ppm")));
    if (mainModule.contains(QStringLiteral("co2")))
        indoor.insert(QStringLiteral("co2_ppm"), mainModule.value(QStringLiteral("co2")).toDouble());
    indoor.insert(QStringLiteral("noise"), reading(mainModule, QStringLiteral("noise"), 0, QStringLiteral("dB")));
    indoor.insert(QStringLiteral("pressure"), reading(mainModule, QStringLiteral("pressure"), 1, QStringLiteral("hPa")));
    indoor.insert(QStringLiteral("updated"), measurementTime(mainModule, QStringLiteral("ts")));
    indoor.insert(QStringLiteral("api"), QStringLiteral("HS"));

    outdoor.insert(QStringLiteral("name"), tr("Outdoors"));
    outdoor.insert(QStringLiteral("online"), outdoorModule.value(QStringLiteral("reachable"), true).toBool());
    outdoor.insert(QStringLiteral("temperature"), reading(outdoorModule, QStringLiteral("temperature"), 1, QStringLiteral("°C")));
    outdoor.insert(QStringLiteral("humidity"), reading(outdoorModule, QStringLiteral("humidity"), 0, QStringLiteral("%")));
    // Homestatus reports a raw battery_level and battery_state. Raw level is
    // NOT a percent (e.g. 5924). Prefer the qualitative state instead.
    const QString batteryState = outdoorModule.value(QStringLiteral("battery_state")).toString().toLower();
    QString battery = QStringLiteral("—");
    if (outdoorModule.contains(QStringLiteral("battery_percent")))
        battery = reading(outdoorModule, QStringLiteral("battery_percent"), 0, QStringLiteral("%"));
    else if (batteryState == QStringLiteral("full"))
        battery = tr("Full");
    else if (batteryState == QStringLiteral("high") || batteryState == QStringLiteral("good"))
        battery = tr("Good");
    else if (batteryState == QStringLiteral("medium"))
        battery = tr("Medium");
    else if (batteryState == QStringLiteral("low"))
        battery = tr("Low");
    else if (batteryState == QStringLiteral("very_low") || batteryState == QStringLiteral("verylow"))
        battery = tr("Very low");
    outdoor.insert(QStringLiteral("battery"), battery);
    outdoor.insert(QStringLiteral("updated"), measurementTime(outdoorModule, QStringLiteral("ts")));
    outdoor.insert(QStringLiteral("api"), QStringLiteral("HS"));
    return true;
}

void NetatmoClient::publishReadings(const QVariantMap &indoor,
                                    const QVariantMap &outdoor)
{
    m_indoor = indoor;
    m_outdoor = outdoor;
    m_bootstrapIndoor.clear();
    m_bootstrapOutdoor.clear();
    saveCache();
    emit readingsChanged();
    const QString source = indoor.value(QStringLiteral("api")).toString();
    qInfo() << "Felis Netatmo: published" << source << "readings";
    if (source == QStringLiteral("HS"))
        setRequestStatus(QString());
    else
        setRequestStatus(m_hsFailureCause.isEmpty()
                         ? tr("Using GST measurements") : m_hsFailureCause);
    setBusy(false);
    setError(QString());
    setUpdateFailed(false);
}
