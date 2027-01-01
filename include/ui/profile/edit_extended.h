#pragma once

#include <QHash>
#include <QWidget>

#include "profile_editor.h"

class QCheckBox;
class QFormLayout;
class QLineEdit;

class EditExtended : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    explicit EditExtended(QWidget *parent);
    void onStart(std::shared_ptr<Configs::Profile> profile) override;
    bool onEnd() override;
    void bindValidation(Validation::Form &form) override;
    bool usesTls() override { return false; }
    bool blocksMultiplex() override { return true; }

private:
    QLineEdit *addField(const QString &key, const QString &label, const QString &value, bool secret = false);
    QString value(const QString &key) const;

    QFormLayout *layout;
    QHash<QString, QLineEdit *> fields;
    QCheckBox *toggle = nullptr;
    std::shared_ptr<Configs::Profile> profile;
};
