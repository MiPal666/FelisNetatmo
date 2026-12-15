#ifndef NETATMOCLIENT_H
#define NETATMOCLIENT_H

#include <QObject>
#include <QVariantMap>
#include <QNetworkAccessManager>
#include <QTimer>
#include <Secrets/secretmanager.h>
#include <functional>
#include <memory>
#include <QLockFile>

class NetatmoClient : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool credentialsReady READ credentialsReady NOTIFY credentialsReadyChanged)
    Q_PROPERTY(bool configured READ configured NOTIFY configuredChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool demoMode READ demoMode NOTIFY demoModeChanged)
    Q_PROPERTY(QString clientId READ clientId NOTIFY configuredChanged)
    Q_PROPERTY(int refreshIntervalMinutes READ refreshIntervalMinutes NOTIFY refreshIntervalChanged)
    Q_PROPERTY(QVariantMap indoor READ indoor NOTIFY readingsChanged)
    Q_PROPERTY(QVariantMap outdoor READ outdoor NOTIFY readingsChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorChanged)
    Q_PROPERTY(QString indoorApiSource READ indoorApiSource NOTIFY readingsChanged)
    Q_PROPERTY(QString outdoorApiSource READ outdoorApiSource NOTIFY readingsChanged)
    Q_PROPERTY(QString requestStatus READ requestStatus NOTIFY requestStatusChanged)
    Q_PROPERTY(bool updateFailed READ updateFailed NOTIFY updateStateChanged)

public:
    explicit NetatmoClient(QObject *parent = nullptr);
    bool configured() const;
    bool credentialsReady() const { return m_credentialsReady; }
    bool busy() const { return m_busy; }
    bool demoMode() const { return m_demo; }
    QString clientId() const { return m_clientId; }
    int refreshIntervalMinutes() const { return m_refreshIntervalMinutes; }
    QVariantMap indoor() const { return m_indoor; }
    QVariantMap outdoor() const { return m_outdoor; }
    QString errorMessage() const { return m_error; }
    QString indoorApiSource() const;
    QString outdoorApiSource() const;
    QString requestStatus() const { return m_requestStatus; }
    bool updateFailed() const { return m_updateFailed; }

    Q_INVOKABLE void saveCredentials(const QString &id, const QString &secret,
                                     const QString &refreshToken);
    Q_INVOKABLE void clearCredentials();
    Q_INVOKABLE void retrySecureStorage();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void refreshIfStale();
    Q_INVOKABLE bool setRefreshIntervalMinutes(int minutes);
    Q_INVOKABLE void setDemoMode(bool enabled);

signals:
    void credentialsReadyChanged();
    void configuredChanged();
    void refreshIntervalChanged();
    void busyChanged();
    void demoModeChanged();
    void readingsChanged();
    void errorChanged();
    void requestStatusChanged();
    void updateStateChanged();

private:
    Sailfish::Secrets::SecretManager m_secretManager;
    QVariantMap m_credentialState;
    QByteArray m_pendingRotation;
    std::unique_ptr<QLockFile> m_credentialLock;
    bool m_credentialsReady = false;
    QNetworkAccessManager m_network;
    QTimer m_refreshTimer;
    qint64 m_lastRefreshAttemptMs = 0;
    int m_refreshIntervalMinutes = 5;
    QString m_homeId;
    QVariantMap m_bootstrapIndoor;
    QVariantMap m_bootstrapOutdoor;
    QString m_clientId;
    QString m_clientSecret;
    QString m_refreshToken;
    QString m_accessToken;
    qint64 m_accessExpires = 0;
    QVariantMap m_indoor;
    QVariantMap m_outdoor;
    QString m_error;
    QString m_requestStatus;
    QString m_hsFailureCause;
    bool m_updateFailed = false;
    bool m_busy = false;
    bool m_demo = false;
    bool m_retriedAuth = false;

    QString configDir() const;
    bool writeJson(const QString &filename, const QVariantMap &data);
    void readSettings();
    using Completion = std::function<void(bool)>;
    using SecretRead = std::function<void(bool, bool, const QByteArray &)>;
    void initializeCredentials();
    void recoverCredentials();
    void readSecret(const QString &id, SecretRead done);
    void deleteSecret(const QString &id, Completion done);
    void cleanupRetired(Completion done);
    void storeCredentials(const QByteArray &payload, bool resetCache, Completion done);
    bool writeCredentialState(const QVariantMap &state);
    bool applyCredentials(const QByteArray &payload);
    void finishInitialization(bool success);
    void storageFailure();
    void finishRemoval();
    bool removeLocalFile(const QString &filename);
    bool resetAccountCache();
    void loadCache();
    void saveCache();
    void setBusy(bool value);
    void setError(const QString &value);
    void setRequestStatus(const QString &value);
    void setUpdateFailed(bool failed);
    void requestToken();
    void requestReadings();
    void requestHomeStatus();
    void requestStationsData(bool forDiscovery);
    void useFallbackOrFetch();
    bool parseStations(const QByteArray &data, QVariantMap &inside,
                       QVariantMap &outside, QString &homeId);
    bool parseHomeStatus(const QByteArray &data, QVariantMap &inside,
                         QVariantMap &outside);
    void publishReadings(const QVariantMap &inside, const QVariantMap &outside);
    void finishWithError(const QString &message);
    static QString reading(const QVariantMap &data, const QString &field,
                           int decimals, const QString &unit);
    static QVariantMap normalise(const QVariantMap &dashboard,
                                 const QVariantMap &device, bool isOutdoor);
    static QString measurementTime(const QVariantMap &data, const QString &key);
};

#endif
