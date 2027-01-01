#pragma once

#include <QJsonArray>

#include "include/configs/outbounds/extracore.h"

namespace Configs {
    class ExtraCoreData;

    class Tailcat final : public outbound {
    public:
        QString privateKey;
        QString serverPublicKey;
        QString serverDiscoKey;
        QString preSharedKey;
        QString derpMapUrl;
        int derpRegion = 0;
        QJsonArray derpServers;
        QJsonObject httpClient;

        QString DisplayType() override;
        bool HasServerEndpoint() override { return false; }
        bool ParseFromJson(const QJsonObject &object) override;
        QJsonObject ExportToJson() override;
        BuildResult Build() override;
        void Validate(Validation::Issues &issues) override;
    };

    class Tor final : public outbound {
    public:
        QString DisplayType() override;
        bool HasServerEndpoint() override { return false; }
        bool ParseFromJson(const QJsonObject &object) override;
        QJsonObject ExportToJson() override;
        BuildResult Build() override;
    };

    class ManagedProxy final : public extracore {
    public:
        enum Kind { ShadowsocksR, Juicity };

        explicit ManagedProxy(Kind kind);

        const Kind kind;
        QString password;
        QString method;
        QString protocol;
        QString obfs;
        QString protocolParam;
        QString obfsParam;
        QString uuid;
        QString sni;
        QString congestion = QStringLiteral("bbr");
        QString certificatePin;
        bool udp = false;
        bool insecure = false;

        QString DisplayType() override;
        bool HasServerEndpoint() override { return true; }
        bool ParseFromLink(const QString &link) override;
        bool ParseFromJson(const QJsonObject &object) override;
        bool ParseFromClash(const clash::Proxies &object) override;
        QJsonObject ExportToJson() override;
        BuildResult Build() override;
        SecurityInfo GetSecurity() override;
        void Validate(Validation::Issues &issues) override;
        QString PrepareExtraCore(ExtraCoreData &data) const;

    private:
        QString profileType() const;
        QJsonObject backendConfig() const;
    };
}
