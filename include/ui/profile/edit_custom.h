#pragma once

#include <QPointer>
#include <QWidget>
#include "profile_editor.h"
#include "ui_edit_custom.h"

QT_BEGIN_NAMESPACE
namespace Ui {
    class EditCustom;
}
QT_END_NAMESPACE

class EditCustom : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    QString preset_core;

    explicit EditCustom(QWidget *parent = nullptr);

    ~EditCustom() override;

    void onStart(std::shared_ptr<Configs::Profile> _ent) override;

    bool onEnd() override;

    void bindValidation(Validation::Form &form) override;

private:
    Ui::EditCustom *ui;
    std::shared_ptr<Configs::Profile> ent;
    QPointer<Validation::Form> form;

private slots:

    void on_as_json_clicked();
    void on_open_json_clicked();
    void on_save_json_clicked();
    void on_check_json_clicked();
};
