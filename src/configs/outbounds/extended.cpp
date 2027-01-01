#include "include/configs/outbounds/extended.h"

#include "include/configs/ConfigBuild.h"
#include "include/configs/ParseDiagnostics.h"
#include "include/configs/common/utils.h"
#include "include/configs/sub/clash.hpp"

#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonArray>
#include <QStandardPaths>
#include <QUuid>
#include <QUrlQuery>

namespace Configs {
    namespace {
        void report(Validation::Issues &issues, const QString &field, const QString &message) {
            if (!message.isEmpty()) issues << Validation::Issue{Validation::Severity::Error, field, message, {}};
        }

        QString loopbackPassword() {
            static const auto password = QUuid::createUuid().toString(QUuid::Id128);
            return password;
        }

        QByteArray decodeSsr(QByteArray value) {
            while (value.size() % 4) value.append('=');
            auto result = QByteArray::fromBase64Encoding(value, QByteArray::Base64UrlEncoding | QByteArray::AbortOnBase64DecodingErrors);
            return result ? result.decoded : QByteArray();
        }
    }

    QString Tailcat::DisplayType() { return QStringLiteral("Tailcat"); }

    bool Tailcat::ParseFromJson(const QJsonObject &object) {
        if (object["type"].toString() != "tailcat") return false;
        outbound::ParseFromJson(object);
        privateKey = object["private_key"].toString();
        serverPublicKey = object["server_public_key"].toString();
        serverDiscoKey = object["server_disco_key"].toString();
        preSharedKey = object["pre_shared_key"].toString();
        derpMapUrl = object["derp_map_url"].toString();
        derpRegion = object["derp_region"].toInt();
        derpServers = object["derp_servers"].toArray();
        if (object["derp_servers"].isString() || object["derp_servers"].isObject()) derpServers.append(object["derp_servers"]);
        httpClient = object["http_client"].toObject();
        return true;
    }

    QJsonObject Tailcat::ExportToJson() {
        auto object = outbound::ExportToJson();
        object["type"] = "tailcat";
        object["server_public_key"] = serverPublicKey;
        object["server_disco_key"] = serverDiscoKey;
        if (!privateKey.isEmpty()) object["private_key"] = privateKey;
        if (!preSharedKey.isEmpty()) object["pre_shared_key"] = preSharedKey;
        if (!derpMapUrl.isEmpty()) object["derp_map_url"] = derpMapUrl;
        if (derpRegion > 0) object["derp_region"] = derpRegion;
        if (!derpServers.isEmpty()) object["derp_servers"] = derpServers;
        if (!httpClient.isEmpty()) object["http_client"] = httpClient;
        return object;
    }

    BuildResult Tailcat::Build() {
        auto object = ExportToJson();
        object.remove("server");
        object.remove("server_port");
        mergeJsonObjects(object, dialFields->Build().object);
        return {object, {}};
    }

    void Tailcat::Validate(Validation::Issues &issues) {
        outbound::Validate(issues);
        report(issues, "server_public_key", Validation::Required(serverPublicKey));
        report(issues, "server_disco_key", Validation::Required(serverDiscoKey));
        if (!derpServers.isEmpty() && (!derpMapUrl.isEmpty() || derpRegion != 0 || !httpClient.isEmpty())) {
            report(issues, "derp_servers", QObject::tr("Use custom DERP servers or a DERP map with its region and HTTP options."));
        }
        if (!derpMapUrl.isEmpty()) {
            const QUrl url(derpMapUrl, QUrl::StrictMode);
            if (!url.isValid() || url.host().isEmpty() || (url.scheme() != "https" && url.scheme() != "http")) {
                report(issues, "derp_map_url", QObject::tr("Enter an HTTP or HTTPS URL."));
            }
        }
        if (derpRegion < 0) report(issues, "derp_region", QObject::tr("Enter a non-negative region ID."));
    }

    QString Tor::DisplayType() { return QStringLiteral("Tor"); }

    bool Tor::ParseFromJson(const QJsonObject &object) {
        if (object["type"].toString() != "tor") return false;
        if (object.contains("executable_path") || object.contains("extra_args") ||
            object.contains("data_directory") || object.contains("torrc")) {
            ParseDiag::Warn("tor", QObject::tr("The imported Tor profile uses the local Tor installation and its default options."), {});
        }
        return outbound::ParseFromJson(object);
    }

    QJsonObject Tor::ExportToJson() {
        auto object = outbound::ExportToJson();
        object["type"] = "tor";
        return object;
    }

    BuildResult Tor::Build() {
        const auto executable = QStandardPaths::findExecutable(QStringLiteral("tor"));
        if (executable.isEmpty()) return {{}, QObject::tr("Tor is missing. Install tor and make it available on PATH.")};
        auto object = ExportToJson();
        object.remove("server");
        object.remove("server_port");
        object["executable_path"] = executable;
        mergeJsonObjects(object, dialFields->Build().object);
        return {object, {}};
    }

    ManagedProxy::ManagedProxy(Kind kind) : kind(kind) {
        socksPort = kind == ShadowsocksR ? 16581 : 16582;
        if (kind == ShadowsocksR) {
            method = QStringLiteral("chacha20-ietf");
            protocol = QStringLiteral("origin");
            obfs = QStringLiteral("plain");
        }
    }

    QString ManagedProxy::profileType() const { return kind == ShadowsocksR ? QStringLiteral("shadowsocksr") : QStringLiteral("juicity"); }

    QString ManagedProxy::DisplayType() { return kind == ShadowsocksR ? QStringLiteral("ShadowsocksR") : QStringLiteral("Juicity"); }

    bool ManagedProxy::ParseFromLink(const QString &link) {
        if (kind == Juicity) {
            const QUrl url(link, QUrl::StrictMode);
            if (url.scheme() != "juicity" || !url.isValid() || !outbound::ParseFromLink(link) || server.isEmpty()) return false;
            std::tie(uuid, password) = UserInfoPair(url);
            const QUrlQuery query(url);
            sni = query.queryItemValue("sni", QUrl::FullyDecoded);
            if (query.hasQueryItem("congestion_control")) congestion = query.queryItemValue("congestion_control", QUrl::FullyDecoded);
            ReadQueryFlag(query, "allow_insecure", insecure);
            certificatePin = query.queryItemValue("pinned_certchain_sha256", QUrl::FullyDecoded);
            if (server_port == 0) server_port = 443;
            return !uuid.isEmpty() && !password.isEmpty();
        }

        if (!link.startsWith("ssr://")) return false;
        const auto decoded = QString::fromUtf8(decodeSsr(link.mid(6).toLatin1()));
        const auto queryStart = decoded.indexOf(QStringLiteral("/?"));
        const auto main = queryStart < 0 ? decoded : decoded.left(queryStart);
        auto fields = main.split(u':');
        if (fields.size() < 6) return false;

        password = QString::fromUtf8(decodeSsr(fields.takeLast().toLatin1()));
        obfs = fields.takeLast();
        method = fields.takeLast();
        protocol = fields.takeLast();
        bool validPort = false;
        server_port = fields.takeLast().toInt(&validPort);
        auto host = fields.join(u':');
        if (host.startsWith(u'[') && host.endsWith(u']')) host = host.mid(1, host.size() - 2);
        server = toAceHost(host);
        if (!validPort || !Validation::Port(QString::number(server_port)).isEmpty() || server.isEmpty() || password.isEmpty()) return false;
        if (queryStart < 0) return true;

        const QUrlQuery query(decoded.mid(queryStart + 2));
        const auto option = [&](const QString &key) { return QString::fromUtf8(decodeSsr(query.queryItemValue(key).toLatin1())); };
        name = option("remarks");
        obfsParam = option("obfsparam");
        protocolParam = option("protoparam");
        return true;
    }

    bool ManagedProxy::ParseFromJson(const QJsonObject &object) {
        if (object["type"].toString() != profileType()) return false;
        outbound::ParseFromJson(object);
        password = object["password"].toString();
        if (object.contains("local_port")) socksPort = object["local_port"].toInt();
        if (kind == Juicity) {
            uuid = object["uuid"].toString();
            sni = object["sni"].toString();
            congestion = object["congestion_control"].toString(QStringLiteral("bbr"));
            certificatePin = object["pinned_certchain_sha256"].toString();
            insecure = object["allow_insecure"].toBool();
        } else {
            method = object["cipher"].toString(object["method"].toString());
            protocol = object["protocol"].toString();
            obfs = object["obfs"].toString();
            protocolParam = object["protocol-param"].toString(object["protocol_param"].toString());
            obfsParam = object["obfs-param"].toString(object["obfs_param"].toString());
            udp = object["udp"].toBool();
        }
        return true;
    }

    bool ManagedProxy::ParseFromClash(const clash::Proxies &object) {
        if (kind != ShadowsocksR || object.type != "ssr") return false;
        outbound::ParseFromClash(object);
        method = QString::fromStdString(object.cipher);
        password = QString::fromStdString(object.password);
        protocol = QString::fromStdString(object.protocol);
        obfs = QString::fromStdString(object.obfs);
        protocolParam = QString::fromStdString(object.protocol_param);
        obfsParam = QString::fromStdString(object.obfs_param);
        udp = object.udp;
        return true;
    }

    QJsonObject ManagedProxy::ExportToJson() {
        auto object = backendConfig();
        object.remove("listen");
        object.remove("port");
        object.remove("name");
        object["type"] = profileType();
        object["tag"] = name;
        object["server"] = server;
        object["server_port"] = server_port;
        object["local_port"] = socksPort;
        return object;
    }

    QJsonObject ManagedProxy::backendConfig() const {
        if (kind == Juicity) {
            QJsonObject config{
                {"server", ::DisplayAddress(server, server_port)}, {"uuid", uuid}, {"password", password},
                {"listen", QStringLiteral("throne:%1@127.0.0.1:%2").arg(loopbackPassword()).arg(socksPort)},
                {"allow_insecure", insecure}, {"congestion_control", congestion},
            };
            if (!sni.isEmpty()) config["sni"] = sni;
            if (!certificatePin.isEmpty()) config["pinned_certchain_sha256"] = certificatePin;
            return config;
        }

        QJsonObject config{{"type", "ssr"}, {"name", "proxy"}, {"server", server}, {"port", server_port},
                           {"cipher", method}, {"password", password}, {"protocol", protocol},
                           {"obfs", obfs}, {"udp", udp}};
        if (!protocolParam.isEmpty()) config["protocol-param"] = protocolParam;
        if (!obfsParam.isEmpty()) config["obfs-param"] = obfsParam;
        return config;
    }

    BuildResult ManagedProxy::Build() {
        QJsonObject object{{"type", "socks"}, {"server", "127.0.0.1"}, {"server_port", socksPort},
                           {"username", "throne"}, {"password", loopbackPassword()}};
        if (kind == ShadowsocksR && !udp) object["network"] = "tcp";
        return {object, {}};
    }

    SecurityInfo ManagedProxy::GetSecurity() {
        if (kind == ShadowsocksR) return {DisplayType(), {}, SecurityLevel::Weak};
        if (insecure && certificatePin.isEmpty()) return {DisplayType(), {}, SecurityLevel::Weak};
        return {DisplayType(), {}, SecurityLevel::Secure};
    }

    void ManagedProxy::Validate(Validation::Issues &issues) {
        outbound::Validate(issues);
        report(issues, "password", Validation::Required(password));
        report(issues, "local_port", Validation::Int(QString::number(socksPort), 1024, 65535));
        if (kind == Juicity) {
            report(issues, "uuid", Validation::Uuid(uuid));
            report(issues, "congestion_control", Validation::OneOf(congestion, {"bbr", "cubic", "new_reno"}));
        } else {
            report(issues, "cipher", Validation::Required(method));
            report(issues, "protocol", Validation::Required(protocol));
            report(issues, "obfs", Validation::Required(obfs));
        }
    }

    QString ManagedProxy::PrepareExtraCore(ExtraCoreData &data) const {
        const auto program = kind == ShadowsocksR ? QStringLiteral("mihomo") : QStringLiteral("juicity-client");
        const auto executable = QStandardPaths::findExecutable(program);
        if (!executable.isEmpty()) data.path = QFileInfo(executable).canonicalFilePath();
        if (data.path.isEmpty()) return QObject::tr("Install %1 and make it available on PATH to use this profile.").arg(program);
        auto config = backendConfig();
        if (kind == ShadowsocksR) {
            data.args = QStringLiteral("-f %s");
            config = QJsonObject{
                {"socks-port", socksPort}, {"allow-lan", false}, {"bind-address", "127.0.0.1"},
                {"authentication", QJsonArray{QStringLiteral("throne:") + loopbackPassword()}},
                {"mode", "rule"}, {"rules", QJsonArray{QStringLiteral("MATCH,proxy")}},
                {"proxies", QJsonArray{config}},
            };
        } else {
            data.args = QStringLiteral("run -c %s");
        }
        data.config = QJsonObject2QString(config, false);
        return {};
    }
}
