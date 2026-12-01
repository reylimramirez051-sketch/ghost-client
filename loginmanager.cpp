#include "loginmanager.h"
#include <QDesktopServices>
#include <QUrl>
#include <QUrlQuery>
#include <QTcpSocket>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QCryptographicHash>
#include <QRandomGenerator>

static const QString kClientId = "3c4acc33-8e57-433a-8bbf-f62bbc60ab5c";
static const QString kRedirect = "http://localhost:8080";
static const QString kScope = "XboxLive.signin offline_access";
static const quint16 kPort = 8080;

static QByteArray b64url(const QByteArray& d) {
    return d.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
}

LoginManager::LoginManager(QObject* parent) : QObject(parent) {
    connect(&m_server, &QTcpServer::newConnection, this, [this]() {
        QTcpSocket* sock = m_server.nextPendingConnection();
        connect(sock, &QTcpSocket::readyRead, this, [this, sock]() {
            QString req = QString::fromUtf8(sock->readAll());
            QString line = req.section("\r\n", 0, 0);              // GET /?code=... HTTP/1.1
            QString path = line.section(' ', 1, 1);
            QUrlQuery q(QUrl("http://localhost" + path));

            QString html = q.hasQueryItem("code")
                ? "<html><body style='font-family:sans-serif;background:#0b1118;color:white;text-align:center;padding-top:80px'>"
                "<h2>Sesion iniciada</h2><p>Ya puedes volver a Ghost Client.</p></body></html>"
                : "<html><body><h2>Error al iniciar sesion</h2></body></html>";
            QByteArray body = html.toUtf8();
            sock->write("HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: "
                + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
            sock->disconnectFromHost();
            m_server.close();

            if (q.hasQueryItem("code")) exchangeCode(q.queryItemValue("code"));
            else fail("Microsoft devolvio un error: " + q.queryItemValue("error_description"));
            });
        });
}

void LoginManager::setStatus(const QString& s) { m_status = s; emit changed(); }

void LoginManager::fail(const QString& msg) {
    m_busy = false;
    m_loggedIn = false;
    setStatus(msg);
}

void LoginManager::login() {
    if (m_busy) return;
    if (!m_server.listen(QHostAddress::LocalHost, kPort)) {
        fail("No se pudo abrir el puerto 8080 (¿otro programa lo usa?)");
        return;
    }
    m_busy = true;

    // PKCE
    QByteArray rnd(32, 0);
    for (auto& c : rnd) c = char(QRandomGenerator::system()->bounded(256));
    m_verifier = b64url(rnd);
    QByteArray challenge = b64url(QCryptographicHash::hash(m_verifier, QCryptographicHash::Sha256));

    QUrl url("https://login.microsoftonline.com/consumers/oauth2/v2.0/authorize");
    QUrlQuery q;
    q.addQueryItem("client_id", kClientId);
    q.addQueryItem("response_type", "code");
    q.addQueryItem("redirect_uri", kRedirect);
    q.addQueryItem("scope", kScope);
    q.addQueryItem("code_challenge", challenge);
    q.addQueryItem("code_challenge_method", "S256");
    q.addQueryItem("prompt", "select_account");
    url.setQuery(q);

    setStatus("Esperando inicio de sesion en el navegador...");
    QDesktopServices::openUrl(url);
}

void LoginManager::logout() {
    m_loggedIn = false;
    m_busy = false;
    m_userName.clear();
    m_mcToken.clear();
    setStatus("");
}

void LoginManager::exchangeCode(const QString& code) {
    setStatus("Verificando cuenta de Microsoft...");
    QUrlQuery f;
    f.addQueryItem("client_id", kClientId);
    f.addQueryItem("grant_type", "authorization_code");
    f.addQueryItem("code", code);
    f.addQueryItem("redirect_uri", kRedirect);
    f.addQueryItem("code_verifier", QString::fromLatin1(m_verifier));
    f.addQueryItem("scope", kScope);

    QNetworkRequest req(QUrl("https://login.microsoftonline.com/consumers/oauth2/v2.0/token"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    QNetworkReply* r = m_net.post(req, f.toString(QUrl::FullyEncoded).toUtf8());
    connect(r, &QNetworkReply::finished, this, [this, r]() {
        r->deleteLater();
        QJsonObject o = QJsonDocument::fromJson(r->readAll()).object();
        if (!o.contains("access_token")) {
            fail("Error de Microsoft: " + o["error_description"].toString());
            return;
        }
        authXbox(o["access_token"].toString());
        });
}

void LoginManager::postJson(const QUrl& url, const QJsonObject& body,
    std::function<void(const QJsonObject&)> onOk) {
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("Accept", "application/json");
    QNetworkReply* r = m_net.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(r, &QNetworkReply::finished, this, [this, r, onOk]() {
        r->deleteLater();
        int status = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QJsonObject o = QJsonDocument::fromJson(r->readAll()).object();
        if (status < 200 || status >= 300) {
            QString extra;
            if (o.contains("XErr")) extra = " (XErr " + QString::number(qint64(o["XErr"].toDouble())) + ")";
            fail(QString("Error HTTP %1%2: %3").arg(status).arg(extra, o["error"].toString()));
            return;
        }
        onOk(o);
        });
}

void LoginManager::authXbox(const QString& msToken) {
    setStatus("Conectando con Xbox Live...");
    QJsonObject props{ {"AuthMethod", "RPS"},
                      {"SiteName", "user.auth.xboxlive.com"},
                      {"RpsTicket", "d=" + msToken} };
    QJsonObject body{ {"Properties", props},
                     {"RelyingParty", "http://auth.xboxlive.com"},
                     {"TokenType", "JWT"} };
    postJson(QUrl("https://user.auth.xboxlive.com/user/authenticate"), body,
        [this](const QJsonObject& o) { authXsts(o["Token"].toString()); });
}

void LoginManager::authXsts(const QString& xblToken) {
    QJsonObject props{ {"SandboxId", "RETAIL"}, {"UserTokens", QJsonArray{xblToken}} };
    QJsonObject body{ {"Properties", props},
                     {"RelyingParty", "rp://api.minecraftservices.com/"},
                     {"TokenType", "JWT"} };
    postJson(QUrl("https://xsts.auth.xboxlive.com/xsts/authorize"), body,
        [this](const QJsonObject& o) {
            QString uhs = o["DisplayClaims"].toObject()["xui"].toArray()
                .at(0).toObject()["uhs"].toString();
            authMinecraft(uhs, o["Token"].toString());
        });
}

void LoginManager::authMinecraft(const QString& uhs, const QString& xstsToken) {
    setStatus("Conectando con Minecraft...");
    QJsonObject body{ {"identityToken", "XBL3.0 x=" + uhs + ";" + xstsToken} };
    postJson(QUrl("https://api.minecraftservices.com/authentication/login_with_xbox"), body,
        [this](const QJsonObject& o) {
            m_mcToken = o["access_token"].toString();
            fetchProfile(m_mcToken);
        });
}

void LoginManager::fetchProfile(const QString& mcToken) {
    QNetworkRequest req(QUrl("https://api.minecraftservices.com/minecraft/profile"));
    req.setRawHeader("Authorization", "Bearer " + mcToken.toUtf8());
    QNetworkReply* r = m_net.get(req);
    connect(r, &QNetworkReply::finished, this, [this, r]() {
        r->deleteLater();
        int status = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QJsonObject o = QJsonDocument::fromJson(r->readAll()).object();
        if (status == 404) { fail("Esta cuenta de Microsoft no tiene Minecraft Java Edition."); return; }
        if (status != 200 || !o.contains("name")) { fail("No se pudo leer el perfil de Minecraft."); return; }
        m_userName = o["name"].toString();
        m_loggedIn = true;
        m_busy = false;
        setStatus("");
        });
}