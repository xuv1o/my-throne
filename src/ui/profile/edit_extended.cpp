#include "include/ui/profile/edit_extended.h"

#include "include/configs/outbounds/extended.h"
#include "include/ui/utils/ValidationForm.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QStandardPaths>

EditExtended::EditExtended(QWidget *parent) : QWidget(parent), layout(new QFormLayout(this)) {}

QLineEdit *EditExtended::addField(const QString &key, const QString &label, const QString &value, bool secret) {
    auto *field = new QLineEdit(value, this);
    field->setObjectName(key);
    if (secret) field->setEchoMode(QLineEdit::Password);
    layout->addRow(label, field);
    fields.insert(key, field);
    return field;
}

QString EditExtended::value(const QString &key) const {
    return fields.value(key)->text().trimmed();
}

void EditExtended::onStart(std::shared_ptr<Configs::Profile> input) {
    profile = std::move(input);
    if (const auto *tailcat = dynamic_cast<Configs::Tailcat *>(profile->outbound.get())) {
        addField("server_public_key", tr("Server public key"), tailcat->serverPublicKey);
        addField("server_disco_key", tr("Server disco key"), tailcat->serverDiscoKey);
        addField("private_key", tr("Client private key"), tailcat->privateKey, true);
        addField("pre_shared_key", tr("Pre-shared key"), tailcat->preSharedKey, true);
        addField("derp_map_url", tr("DERP map URL"), tailcat->derpMapUrl);
        addField("derp_region", tr("DERP region ID"), tailcat->derpRegion > 0 ? QString::number(tailcat->derpRegion) : QString());
        return;
    }

    auto *proxy = dynamic_cast<Configs::ManagedProxy *>(profile->outbound.get());
    const auto program = !proxy ? QStringLiteral("tor") :
        proxy->kind == Configs::ManagedProxy::ShadowsocksR ? QStringLiteral("mihomo") : QStringLiteral("juicity-client");
    auto *status = new QLabel(this);
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    const auto executable = QStandardPaths::findExecutable(program);
    status->setText(executable.isEmpty()
        ? tr("Install %1 and make it available on PATH before connecting.").arg(program)
        : tr("Uses %1").arg(executable));
    layout->addRow(status);
    if (!proxy) {
        layout->addRow(new QLabel(tr("Tor carries TCP traffic."), this));
        return;
    }

    addField("password", tr("Password"), proxy->password, true);
    if (proxy->kind == Configs::ManagedProxy::ShadowsocksR) {
        addField("cipher", tr("Cipher"), proxy->method);
        addField("protocol", tr("SSR protocol"), proxy->protocol);
        addField("protocol_param", tr("Protocol parameter"), proxy->protocolParam);
        addField("obfs", tr("Obfuscation"), proxy->obfs);
        addField("obfs_param", tr("Obfuscation parameter"), proxy->obfsParam);
        toggle = new QCheckBox(tr("Relay UDP"), this);
        toggle->setChecked(proxy->udp);
    } else {
        addField("uuid", tr("UUID"), proxy->uuid);
        addField("sni", tr("TLS server name"), proxy->sni);
        addField("pinned_certchain_sha256", tr("Certificate chain pin"), proxy->certificatePin);
        addField("congestion_control", tr("Congestion control"), proxy->congestion)->setPlaceholderText(tr("bbr, cubic, or new_reno"));
        toggle = new QCheckBox(tr("Skip certificate verification"), this);
        toggle->setChecked(proxy->insecure);
    }
    addField("local_port", tr("Local bridge port"), QString::number(proxy->socksPort));
    layout->addRow(toggle);
}

bool EditExtended::onEnd() {
    if (auto *tailcat = dynamic_cast<Configs::Tailcat *>(profile->outbound.get())) {
        tailcat->serverPublicKey = value("server_public_key");
        tailcat->serverDiscoKey = value("server_disco_key");
        tailcat->privateKey = value("private_key");
        tailcat->preSharedKey = value("pre_shared_key");
        tailcat->derpMapUrl = value("derp_map_url");
        tailcat->derpRegion = value("derp_region").toInt();
    } else if (auto *proxy = dynamic_cast<Configs::ManagedProxy *>(profile->outbound.get())) {
        proxy->password = fields.value("password")->text();
        proxy->socksPort = value("local_port").toInt();
        if (proxy->kind == Configs::ManagedProxy::ShadowsocksR) {
            proxy->method = value("cipher");
            proxy->protocol = value("protocol");
            proxy->protocolParam = value("protocol_param");
            proxy->obfs = value("obfs");
            proxy->obfsParam = value("obfs_param");
            proxy->udp = toggle->isChecked();
        } else {
            proxy->uuid = value("uuid");
            proxy->sni = value("sni");
            proxy->certificatePin = value("pinned_certchain_sha256");
            proxy->congestion = value("congestion_control");
            proxy->insecure = toggle->isChecked();
        }
    }
    return true;
}

void EditExtended::bindValidation(Validation::Form &form) {
    using namespace Validation;
    for (const auto *key : {"server_public_key", "server_disco_key", "password", "cipher", "protocol", "obfs"}) {
        if (auto *field = fields.value(QLatin1String(key))) form.bind(field, Rules::Required(), this);
    }
    if (auto *field = fields.value("derp_region")) form.bind(field, Rules::Int(0, 2147483647), this);
    if (auto *field = fields.value("uuid")) form.bind(field, [](const QString &text) { return Uuid(text); }, this);
    if (auto *field = fields.value("congestion_control")) {
        form.bind(field, Rules::OneOf({"bbr", "cubic", "new_reno"}, Empty::Required), this);
    }
    if (auto *field = fields.value("local_port")) form.bind(field, Rules::Int(1024, 65535, Empty::Required), this);
}
