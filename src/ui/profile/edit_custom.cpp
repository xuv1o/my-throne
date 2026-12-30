#include "include/ui/profile/edit_custom.h"

#include "include/api/RPC.h"
#include "include/global/Utils.hpp"
#include "include/ui/utils/NativeFileDialog.h"
#include "include/ui/utils/ValidationForm.h"
#include "include/ui/widget/json/JsonEditorDialog.h"
#include "include/ui/widget/json/SchemaStore.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMessageBox>
#include <QSaveFile>

namespace {
    constexpr qint64 kMaxXrayJsonBytes = 4 * 1024 * 1024;
}

EditCustom::EditCustom(QWidget *parent) : QWidget(parent), ui(new Ui::EditCustom) {
    ui->setupUi(this);
    ui->config_simple->setPlaceholderText(
        "example:\n"
        "  server-address: \"127.0.0.1:%mapping_port%\"\n"
        "  listen-address: \"127.0.0.1\"\n"
        "  listen-port: %socks_port%\n"
        "  host: your-domain.com\n"
        "  sni: your-domain.com\n");
}

EditCustom::~EditCustom() {
    delete ui;
}

void EditCustom::onStart(std::shared_ptr<Configs::Profile> _ent) {
    this->ent = _ent;
    auto outbound = this->ent->Custom();

    if (preset_core == Configs::Custom::CustomOutbound) {
        preset_command = preset_config = "";
        ui->config_simple->setPlaceholderText(
            "{\n"
            "    \"type\": \"socks\",\n"
            "    // ...\n"
            "}");
    } else if (preset_core == Configs::Custom::CustomFullConfig) {
        preset_command = preset_config = "";
        ui->config_simple->setPlaceholderText(
            "{\n"
            "    \"inbounds\": [],\n"
            "    \"outbounds\": []\n"
            "}");
    } else if (preset_core == Configs::Custom::CustomXrayOutbound) {
        preset_command = preset_config = "";
        ui->config_simple->setPlaceholderText(
            "{\n"
            "    \"protocol\": \"vless\",\n"
            "    \"settings\": { /* ... */ }\n"
            "}");
    } else if (preset_core == Configs::Custom::CustomXrayFullConfig) {
        preset_command = preset_config = "";
        ui->config_simple->setPlaceholderText(
            "{\n"
            "    \"inbounds\": [],\n"
            "    \"outbounds\": [],\n"
            "    \"routing\": {}\n"
            "}");
    }

    ui->config_simple->setPlainText(outbound->config);

    if (preset_core == Configs::Custom::CustomOutbound) {
        ui->core_l->setText(tr("Outbound JSON, please read the documentation."));
    } else if (preset_core == Configs::Custom::CustomXrayOutbound) {
        ui->core_l->setText(tr("Xray outbound JSON, please read the Xray documentation."));
    } else if (preset_core == Configs::Custom::CustomXrayFullConfig) {
        ui->core_l->setText(tr("Native Xray JSON. Throne adds its bridge and handles system proxy and TUN."));
    } else {
        ui->core_l->setText(tr("Please fill the complete config."));
    }
    ui->xray_tools->setVisible(preset_core == Configs::Custom::CustomXrayOutbound ||
                              preset_core == Configs::Custom::CustomXrayFullConfig);
}

bool EditCustom::onEnd() {
    if (get_edit_text_name().isEmpty()) {
        MessageBoxWarning(software_name, tr("Name cannot be empty."));
        return false;
    }

    auto outbound = this->ent->Custom();

    outbound->config = ui->config_simple->toPlainText();
    outbound->type = preset_core;

    return true;
}

void EditCustom::bindValidation(Validation::Form &form) {
    this->form = &form;
    // Untrimmed, so the reported line numbers match the editor.
    form.bind(ui->config_simple, [this](const QString &text) { return Configs::Checks::CustomConfig(preset_core, text); }, this)
        .raw()
        .label(tr("Config"));
}

void EditCustom::on_as_json_clicked() {
    auto editor = new JsonEdit::JsonEditorDialog(QString2QJsonObject(ui->config_simple->toPlainText()), this);
    if (preset_core == Configs::Custom::CustomOutbound) {
        editor->SetValidator(JsonEdit::SingBoxValidator({JsonEdit::SingBox::Outbound, JsonEdit::SingBox::Endpoint}));
    } else if (preset_core == Configs::Custom::CustomFullConfig) {
        editor->SetValidator(JsonEdit::SingBoxValidator(JsonEdit::SingBox::Config));
    }
    auto result = editor->OpenEditor();
    if (!result.isEmpty()) {
        ui->config_simple->setPlainText(QJsonObject2QString(result, false));
        if (form) form->revalidate(ui->config_simple);
    }
    editor->deleteLater();
}

void EditCustom::on_open_xray_clicked() {
    const auto path = NativeFileDialog::getOpenFileName(this, tr("Open Xray JSON"), {}, tr("JSON files (*.json);;All files (*)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        MessageBoxWarning(tr("Open Xray JSON"), file.errorString());
        return;
    }
    const auto bytes = file.read(kMaxXrayJsonBytes + 1);
    if (file.error() != QFileDevice::NoError || bytes.size() > kMaxXrayJsonBytes) {
        MessageBoxWarning(tr("Open Xray JSON"), file.error() == QFileDevice::NoError
                              ? tr("The JSON file is larger than 4 MiB.") : file.errorString());
        return;
    }
    const auto text = QString::fromUtf8(bytes);
    if (const auto error = Configs::Checks::CustomConfig(preset_core, text); !error.isEmpty()) {
        MessageBoxWarning(tr("Open Xray JSON"), error);
        return;
    }
    if (!ui->config_simple->toPlainText().trimmed().isEmpty() &&
        QMessageBox::question(this, tr("Open Xray JSON"), tr("Replace the JSON currently in the editor?")) != QMessageBox::Yes) return;
    ui->config_simple->setPlainText(text);
    if (form) form->revalidate(ui->config_simple);
}

void EditCustom::on_save_xray_clicked() {
    const auto text = ui->config_simple->toPlainText();
    if (const auto error = Configs::Checks::CustomConfig(preset_core, text); !error.isEmpty()) {
        MessageBoxWarning(tr("Save Xray JSON"), error);
        return;
    }
    const auto path = NativeFileDialog::getSaveFileName(this, tr("Save Xray JSON"), QStringLiteral("xray.json"), tr("JSON files (*.json)"));
    if (path.isEmpty()) return;
    QSaveFile file(path);
    const auto bytes = text.toUtf8();
    if (!file.open(QIODevice::WriteOnly) ||
        !file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner) ||
        file.write(bytes) != bytes.size() || !file.commit()) {
        MessageBoxWarning(tr("Save Xray JSON"), file.errorString());
    }
}

void EditCustom::on_check_xray_clicked() {
    const auto text = ui->config_simple->toPlainText();
    if (const auto error = Configs::Checks::CustomConfig(preset_core, text); !error.isEmpty()) {
        MessageBoxWarning(tr("Xray config check"), error);
        return;
    }
    if (API::defaultClient == nullptr || !API::defaultClient->IsConnected()) {
        MessageBoxWarning(tr("Xray config check"), tr("The core is not connected."));
        return;
    }
    auto config = QJsonDocument::fromJson(text.toUtf8()).object();
    if (preset_core == Configs::Custom::CustomXrayOutbound) {
        config = QJsonObject{{QStringLiteral("outbounds"), QJsonArray{config}}};
    }
    const auto payload = QString::fromUtf8(QJsonDocument(config).toJson(QJsonDocument::Compact));
    ui->check_xray->setEnabled(false);
    runOnNewThread([self = QPointer<EditCustom>(this), payload, text] {
        bool ok = false;
        const auto error = API::defaultClient->CheckConfig(&ok, payload, true);
        runOnUiThread([self, ok, error, text] {
            if (!self) return;
            self->ui->check_xray->setEnabled(true);
            if (self->ui->config_simple->toPlainText() != text) return;
            if (!ok) {
                MessageBoxWarning(tr("Xray config check"), tr("The core did not answer."));
            } else if (!error.isEmpty()) {
                MessageBoxWarning(tr("Xray config check"), error);
            } else {
                QMessageBox::information(self, tr("Xray config check"), tr("Xray accepted the configuration."));
            }
        });
    });
}
