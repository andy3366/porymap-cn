#include "preferenceeditor.h"
#include "ui_preferenceeditor.h"
#include "noscrollcombobox.h"
#include "message.h"

#include <QAbstractButton>
#include <QCoreApplication>
#include <QRegularExpression>
#include <QDirIterator>
#include <QFontDialog>
#include <QToolTip>


PreferenceEditor::PreferenceEditor(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::PreferenceEditor)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);

    ui->comboBox_ColorSpace->setMinimumContentsLength(0);
    ui->comboBox_ApplicationTheme->setMinimumContentsLength(0);
    ui->comboBox_Language->setMinimumContentsLength(0);

    connect(ui->buttonBox, &QDialogButtonBox::clicked, this, &PreferenceEditor::dialogButtonClicked);

    connect(ui->pushButton_CustomizeApplicationFont, &QPushButton::clicked, [this] {
        openFontDialog(&this->applicationFont);
    });
    connect(ui->pushButton_CustomizeMapListFont, &QPushButton::clicked, [this] {
        openFontDialog(&this->mapListFont);
    });
    connect(ui->pushButton_ResetApplicationFont, &QPushButton::clicked, [this] {
        this->applicationFont = QFont();
        QToolTip::showText(ui->pushButton_ResetApplicationFont->mapToGlobal(QPoint(0, 0)), tr("Font reset!"));
    });
    connect(ui->pushButton_ResetMapListFont, &QPushButton::clicked, [this] {
        this->mapListFont = PorymapConfig::defaultMapListFont();
        QToolTip::showText(ui->pushButton_ResetMapListFont->mapToGlobal(QPoint(0, 0)), tr("Font reset!"));
    });

    initFields();
    updateFields();
}

PreferenceEditor::~PreferenceEditor()
{
    delete ui;
}

void PreferenceEditor::initFields() {
    QStringList themes = { "default" };
    static const QRegularExpression re(":/themes/([A-z0-9_-]+).qss");
    QDirIterator it(":/themes", QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QString themeName = re.match(it.next()).captured(1);
        if (!themes.contains(themeName)) {
            themes.append(themeName);
        }
    }
    ui->comboBox_ApplicationTheme->addItems(themes);

    ui->comboBox_Language->addItem(tr("System"), "system");
    ui->comboBox_Language->addItem(QStringLiteral("en_US"), "en_US");

    const QString translationsPath = QCoreApplication::applicationDirPath() + "/translations";
    QDirIterator translationIt(translationsPath, {"*.qm"}, QDir::Files);
    static const QRegularExpression translationFileRegex("^([a-z]{2}_[A-Z]{2})\\.qm$");
    while (translationIt.hasNext()) {
        translationIt.next();
        const auto match = translationFileRegex.match(translationIt.fileName());
        if (!match.hasMatch())
            continue;

        const QString localeName = match.captured(1);
        if (ui->comboBox_Language->findData(localeName) < 0)
            ui->comboBox_Language->addItem(localeName, localeName);
    }

    static const QMap<QString, int> colorSpaces = {
        {"---",           0},
        {"sRGB",          QColorSpace::SRgb},
        {"sRGB Linear",   QColorSpace::SRgbLinear},
        {"Adobe RGB",     QColorSpace::AdobeRgb},
        {"Display P3",    QColorSpace::DisplayP3},
        {"ProPhoto RGB",  QColorSpace::ProPhotoRgb},
#if (QT_VERSION >= QT_VERSION_CHECK(6, 8, 0))
        // Qt 6.8.0 introduced additional color spaces
        {"BT.2020",       QColorSpace::Bt2020},
        {"BT.2100 (PQ)",  QColorSpace::Bt2100Pq},
        {"BT.2100 (HLG)", QColorSpace::Bt2100Hlg},
#endif
    };
    for (auto it = colorSpaces.constBegin(); it != colorSpaces.constEnd(); it++) {
        ui->comboBox_ColorSpace->addItem(it.key(), it.value());
    }
}

void PreferenceEditor::updateFields() {
    ui->comboBox_ApplicationTheme->setTextItem(porymapConfig.theme);
    int languageIndex = ui->comboBox_Language->findData(porymapConfig.language);
    ui->comboBox_Language->setCurrentIndex(languageIndex >= 0 ? languageIndex : 0);
    if (porymapConfig.eventSelectionShapeMode == QGraphicsPixmapItem::MaskShape) {
        ui->radioButton_OnSprite->setChecked(true);
    } else if (porymapConfig.eventSelectionShapeMode == QGraphicsPixmapItem::BoundingRectShape) {
        ui->radioButton_WithinRect->setChecked(true);
    }
    ui->comboBox_ColorSpace->setNumberItem(porymapConfig.imageExportColorSpaceId);
    ui->lineEdit_TextEditorOpenFolder->setText(porymapConfig.textEditorOpenFolder);
    ui->lineEdit_TextEditorGotoLine->setText(porymapConfig.textEditorGotoLine);
    ui->checkBox_MonitorProjectFiles->setChecked(porymapConfig.monitorFiles);
    ui->checkBox_OpenRecentProject->setChecked(porymapConfig.reopenOnLaunch);
    ui->checkBox_CheckForUpdates->setChecked(porymapConfig.checkForUpdates);
    ui->checkBox_DisableEventWarning->setChecked(porymapConfig.eventDeleteWarningDisabled);
    ui->checkBox_ShowProjectLoadingScreen->setChecked(porymapConfig.showProjectLoadingScreen);

    if (porymapConfig.scriptAutocompleteMode == ScriptAutocompleteMode::MapOnly) {
        ui->radioButton_AutocompleteMapScripts->setChecked(true);
    } else if (porymapConfig.scriptAutocompleteMode == ScriptAutocompleteMode::MapAndCommon) {
        ui->radioButton_AutocompleteCommonScripts->setChecked(true);
    } else if (porymapConfig.scriptAutocompleteMode == ScriptAutocompleteMode::All) {
        ui->radioButton_AutocompleteAllScripts->setChecked(true);
    }

    auto logTypeEnd = porymapConfig.statusBarLogTypes.end();
    ui->checkBox_StatusErrors->setChecked(porymapConfig.statusBarLogTypes.find(LogType::LOG_ERROR) != logTypeEnd);
    ui->checkBox_StatusWarnings->setChecked(porymapConfig.statusBarLogTypes.find(LogType::LOG_WARN) != logTypeEnd);
    ui->checkBox_StatusInformation->setChecked(porymapConfig.statusBarLogTypes.find(LogType::LOG_INFO) != logTypeEnd);

    this->applicationFont = porymapConfig.applicationFont;
    this->mapListFont = porymapConfig.mapListFont;
}

void PreferenceEditor::saveFields() {
    bool needsProjectReload = false;

    bool changedTheme = false;
    if (ui->comboBox_ApplicationTheme->currentText() != porymapConfig.theme) {
        porymapConfig.theme = ui->comboBox_ApplicationTheme->currentText();
        changedTheme = true;
    }

    bool changedLanguage = false;
    if (ui->comboBox_Language->currentData().toString() != porymapConfig.language) {
        porymapConfig.language = ui->comboBox_Language->currentData().toString();
        changedLanguage = true;
    }

    auto scriptAutocompleteMode = ScriptAutocompleteMode::MapOnly;
    if (ui->radioButton_AutocompleteCommonScripts->isChecked()) {
        scriptAutocompleteMode = ScriptAutocompleteMode::MapAndCommon;
    } else if (ui->radioButton_AutocompleteAllScripts->isChecked()) {
        scriptAutocompleteMode = ScriptAutocompleteMode::All;
    }
    if (scriptAutocompleteMode != porymapConfig.scriptAutocompleteMode) {
        porymapConfig.scriptAutocompleteMode = scriptAutocompleteMode;
        emit scriptSettingsChanged(scriptAutocompleteMode);
    }

    porymapConfig.imageExportColorSpaceId = ui->comboBox_ColorSpace->currentData().toInt();
    porymapConfig.eventSelectionShapeMode = ui->radioButton_OnSprite->isChecked() ? QGraphicsPixmapItem::MaskShape : QGraphicsPixmapItem::BoundingRectShape;
    porymapConfig.textEditorOpenFolder = ui->lineEdit_TextEditorOpenFolder->text();
    porymapConfig.textEditorGotoLine = ui->lineEdit_TextEditorGotoLine->text();
    porymapConfig.reopenOnLaunch = ui->checkBox_OpenRecentProject->isChecked();
    porymapConfig.checkForUpdates = ui->checkBox_CheckForUpdates->isChecked();
    porymapConfig.eventDeleteWarningDisabled = ui->checkBox_DisableEventWarning->isChecked();
    porymapConfig.showProjectLoadingScreen = ui->checkBox_ShowProjectLoadingScreen->isChecked();

    porymapConfig.statusBarLogTypes.clear();
    if (ui->checkBox_StatusErrors->isChecked()) porymapConfig.statusBarLogTypes.insert(LogType::LOG_ERROR);
    if (ui->checkBox_StatusWarnings->isChecked()) porymapConfig.statusBarLogTypes.insert(LogType::LOG_WARN);
    if (ui->checkBox_StatusInformation->isChecked()) porymapConfig.statusBarLogTypes.insert(LogType::LOG_INFO);

    if (porymapConfig.monitorFiles != ui->checkBox_MonitorProjectFiles->isChecked()) {
        porymapConfig.monitorFiles = ui->checkBox_MonitorProjectFiles->isChecked();
        needsProjectReload = true;
    }

    if (porymapConfig.applicationFont != this->applicationFont) {
        porymapConfig.applicationFont = this->applicationFont;
        changedTheme = true;
    }
    if (porymapConfig.mapListFont != this->mapListFont) {
        porymapConfig.mapListFont = this->mapListFont;
        changedTheme = true;
    }

    if (changedTheme) {
        emit themeChanged(porymapConfig.theme);
    }

    porymapConfig.save();
    emit preferencesSaved();

    if (changedLanguage) {
        Message message(QMessageBox::Information,
                        tr("Please restart Porymap to apply the language change."),
                        QMessageBox::NoButton, this);
        auto *restartButton = message.addButton(tr("Restart Now"), QMessageBox::AcceptRole);
        message.setDefaultButton(restartButton);
        // Handle Esc/close via the reject button so only "Restart Now" restarts.
        QAbstractButton *cancelButton = message.addButton(tr("Later"), QMessageBox::RejectRole);
        message.setEscapeButton(cancelButton);
        bool restart = false;
        connect(restartButton, &QAbstractButton::clicked, &message, [&restart] { restart = true; });
        message.exec();
        if (!restart)
            return;
        emit restartRequested();
        return;
    }

    if (needsProjectReload) {
        auto message = tr("Some changes will only take effect after reloading the project. Reload the project now?");
        if (QuestionMessage::show(message, this) == QMessageBox::Yes) {
            emit reloadProjectRequested();
        }
    }
}

void PreferenceEditor::dialogButtonClicked(QAbstractButton *button) {
    auto buttonRole = ui->buttonBox->buttonRole(button);
    if (buttonRole == QDialogButtonBox::AcceptRole) {
        saveFields();
        close();
    } else if (buttonRole == QDialogButtonBox::ApplyRole) {
        saveFields();
    } else if (buttonRole == QDialogButtonBox::RejectRole) {
        close();
    }
}

void PreferenceEditor::openFontDialog(QFont *font) {
    auto dialog = new QFontDialog(*font, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setOption(QFontDialog::DontUseNativeDialog);
    connect(dialog, &QFontDialog::fontSelected, [font](const QFont &selectedFont) {
        *font = selectedFont;
    });
    dialog->open();
}
