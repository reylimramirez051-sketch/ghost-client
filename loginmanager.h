#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QTcpServer>
#include <QJsonObject>
#include <functional>

class LoginManager : public QObject {
    Q_OBJECT
        Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY changed)
        Q_PROPERTY(bool busy READ busy NOTIFY changed)
        Q_PROPERTY(QString userName READ userName NOTIFY changed)
        Q_PROPERTY(QString status READ status NOTIFY changed)

public:
    explicit LoginManager(QObject* parent = nullptr);

    Q_INVOKABLE void login();
    Q_INVOKABLE void logout();

    bool loggedIn() const { return m_loggedIn; }
    bool busy() const { return m_busy; }
    QString userName() const { return m_userName; }
    QString status() const { return m_status; }

signals:
    void changed();

private:
    void exchangeCode(const QString& code);
    void authXbox(const QString& msToken);
    void authXsts(const QString& xblToken);
    void authMinecraft(const QString& uhs, const QString& xstsToken);
    void fetchProfile(const QString& mcToken);
    void fail(const QString& msg);
    void setStatus(const QString& s);
    void postJson(const QUrl& url, const QJsonObject& body,
        std::function<void(const QJsonObject&)> onOk);

    QNetworkAccessManager m_net;
    QTcpServer m_server;
    QByteArray m_verifier;
    QString m_mcToken;
    QString m_userName;
    QString m_status;
    bool m_loggedIn = false;
    bool m_busy = false;
};