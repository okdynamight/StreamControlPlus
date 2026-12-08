#include "scheduledialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTemporaryFile>
#include <QTimer>
#include "../portablesettings.h"
#include <QUrl>
#include <QUrlQuery>
#include <QRegularExpression>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QMap>
#include <QPair>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSet>
#include <QVBoxLayout>
#include <QStringConverter>
#include <utility>

namespace {
// Convert a normal share/edit link or a published-sheet link to a CSV URL.
QString googleSheetCsvUrl(const QString &input, QString *error)
{
    const QUrl url(input.trimmed());
    if (!url.isValid() || url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) != 0 ||
        url.host().compare(QStringLiteral("docs.google.com"), Qt::CaseInsensitive) != 0 ||
        !url.userInfo().isEmpty() || (url.port() != -1 && url.port() != 443)) {
        *error = QObject::tr("Enter an HTTPS Google Sheets link from docs.google.com."); return QString();
    }
    const QString path = url.path();
    const QRegularExpression publishedPattern(QStringLiteral("^/spreadsheets/d/e/([A-Za-z0-9_-]+)/(pub|pubhtml)$"));
    const QRegularExpression sheetPattern(QStringLiteral("^/spreadsheets/d/([A-Za-z0-9_-]+)(?:/(?:edit|view|export|preview|htmlview))?/?$"));
    const QRegularExpressionMatch published = publishedPattern.match(path);
    const QRegularExpressionMatch sheet = sheetPattern.match(path);
    if (!published.hasMatch() && !sheet.hasMatch()) {
        *error = QObject::tr("This is not a recognized Google Sheets share, edit, or published link."); return QString();
    }
    const QUrlQuery query(url);
    const QUrlQuery fragment(url.fragment());
    QString gid;
    if (fragment.hasQueryItem(QStringLiteral("gid"))) gid = fragment.queryItemValue(QStringLiteral("gid"));
    else if (query.hasQueryItem(QStringLiteral("gid"))) gid = query.queryItemValue(QStringLiteral("gid"));
    if (!gid.isEmpty() && !QRegularExpression(QStringLiteral("^[0-9]+$")).match(gid).hasMatch()) {
        *error = QObject::tr("The sheet tab ID (gid) must contain only digits."); return QString();
    }
    QUrl result;
    result.setScheme(QStringLiteral("https"));
    result.setHost(QStringLiteral("docs.google.com"));
    QUrlQuery output;
    if (published.hasMatch()) {
        result.setPath(QStringLiteral("/spreadsheets/d/e/") + published.captured(1) + QStringLiteral("/pub"));
        output.addQueryItem(QStringLiteral("output"), QStringLiteral("csv"));
        if (!gid.isEmpty()) output.addQueryItem(QStringLiteral("single"), QStringLiteral("true"));
    } else {
        result.setPath(QStringLiteral("/spreadsheets/d/") + sheet.captured(1) + QStringLiteral("/export"));
        output.addQueryItem(QStringLiteral("format"), QStringLiteral("csv"));
    }
    if (!gid.isEmpty()) output.addQueryItem(QStringLiteral("gid"), gid);
    result.setQuery(output);
    return result.toString(QUrl::FullyEncoded);
}

// CSV parser for schedule imports: quoted commas, escaped quotes, CRLF, and
// embedded newlines. Reject incomplete/malformed input instead of publishing it.
bool parseCsv(const QString &input, QList<QStringList> *rows, QString *error, QChar delimiter = QLatin1Char(','))
{
    QString value;
    QStringList row;
    bool quoted = false, closedQuote = false, fieldStarted = false;
    for (qsizetype i = 0; i < input.size(); ++i) {
        const QChar ch = input.at(i);
        if (quoted) {
            if (ch == '"') {
                if (i + 1 < input.size() && input.at(i + 1) == '"') {
                    value += '"'; ++i;
                } else { quoted = false; closedQuote = true; }
            } else { value += ch; }
            continue;
        }
        if (closedQuote && ch != delimiter && ch != '\n' && ch != '\r') {
            *error = QObject::tr("Unexpected character after a closing quote."); return false;
        }
        if (ch == '"') {
            if (fieldStarted) { *error = QObject::tr("Unexpected quote in an unquoted field."); return false; }
            quoted = true; fieldStarted = true;
        } else if (ch == delimiter || ch == '\n' || ch == '\r') {
            row.append(value); value.clear(); closedQuote = false; fieldStarted = false;
            if (ch == '\n' || ch == '\r') {
                rows->append(row); row.clear();
                if (ch == '\r' && i + 1 < input.size() && input.at(i + 1) == '\n') ++i;
            }
        } else { value += ch; fieldStarted = true; }
    }
    if (quoted) { *error = QObject::tr("A quoted field is not closed."); return false; }
    if (fieldStarted || closedQuote || !row.isEmpty()) { row.append(value); rows->append(row); }
    return true;
}

bool mapHoraroColumns(const QStringList &header, QWidget *parent, QMap<QString, int> *mapping)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(QObject::tr("Map Horaro columns"));
    auto *layout = new QVBoxLayout(&dialog);
    auto *description = new QLabel(QObject::tr("Choose which source column contains each schedule field."), &dialog);
    description->setWordWrap(true);
    layout->addWidget(description);
    dialog.resize(650, 650);
    auto *scroll = new QScrollArea(&dialog); scroll->setWidgetResizable(true);
    auto *content = new QWidget(scroll); auto *form = new QFormLayout(content);
    scroll->setWidget(content); layout->addWidget(scroll);
    QList<QPair<QString, QStringList>> fields = {
        {"scheduled_start", {"Scheduled", "Scheduled start", "Time"}},
        {"game", {"Game", "ゲーム"}}, {"category", {"Category", "カテゴリ"}},
        {"system", {"Console", "System", "Platform", "機種"}},
        {"release_year", {"Release year", "Year"}}, {"estimate", {"Length", "Estimate"}},
        {"players", {"Runners", "Players", "Runner", "走者"}}, {"pronouns", {"Pronouns"}},
        {"stream_platform", {"Stream platform", "Streaming platform", "stream_platform"}}
    };
    for (int i=1; i<=4; ++i) {
        fields.append({QString("runner_%1").arg(i), {QString("runner_%1").arg(i), QString("Runner %1").arg(i)}});
        fields.append({QString("runner_%1_pronouns").arg(i), {QString("runner_%1_pronouns").arg(i)}});
        fields.append({QString("runner_%1_platform").arg(i), {QString("runner_%1_platform").arg(i)}});
        fields.append({QString("runner_%1_service").arg(i), {QString("runner_%1_service").arg(i)}});
    }
    QMap<QString, QComboBox *> boxes;
    for (const auto &field : fields) {
        auto *box = new QComboBox(&dialog);
        box->addItem(QObject::tr("Not provided"), -1);
        for (qsizetype i = 0; i < header.size(); ++i) box->addItem(header.at(i), int(i));
        for (const QString &candidate : field.second) {
            int selected = -1;
            for (qsizetype i = 0; i < header.size(); ++i)
                if (header.at(i).compare(candidate, Qt::CaseInsensitive) == 0) { selected = int(i); break; }
            if (selected >= 0) { box->setCurrentIndex(selected + 1); break; }
        }
        form->addRow(field.first, box);
        boxes.insert(field.first, box);
    }
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return false;
    for (auto it = boxes.constBegin(); it != boxes.constEnd(); ++it)
        mapping->insert(it.key(), it.value()->currentData().toInt());
    return true;
}

QString entryLabel(const QJsonObject &entry)
{
    const QString rawGame = entry.value("game").toString();
    const QString game = rawGame.trimmed().isEmpty() ? QObject::tr("(Untitled segment)") : rawGame;
    const QString start = entry.value("scheduled_start").toString();
    QStringList details; if (!start.isEmpty()) details << start; details << game;
    for (const auto &key : {"category", "players", "estimate"}) { const QString v = entry.value(key).toString().trimmed(); if (!v.isEmpty() && v != "-") details << v; }
    return details.join(QStringLiteral(" — "));
}
}

ScheduleDialog::ScheduleDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Schedule"));
    resize(700, 380);
    auto *layout = new QVBoxLayout(this);
    network = new QNetworkAccessManager(this);
    refreshTimer = new QTimer(this);
    refreshTimer->setInterval(60000);
    connect(refreshTimer, &QTimer::timeout, this, [this] { refreshGoogleSheet(); });
    auto *open = new QPushButton(tr("Open schedule CSV…"), this);
    auto *sheet = new QPushButton(tr("Connect Google Sheet…"), this);
    autoPublishSheet = new QCheckBox(tr("Automatically publish refreshed sheet data"), this);
    PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("Schedule"));
    sheetUrl = saved.value("sheetUrl").toString(); outputPath = saved.value("outputPath").toString();
    autoPublishSheet->setChecked(saved.value("autoPublish", false).toBool());
    connect(autoPublishSheet, &QCheckBox::toggled, this, [](bool value) { PortableSettings s(QStringLiteral("StreamControlPlus"), QStringLiteral("Schedule")); s.setValue("autoPublish", value); });
    inputLabel = new QLabel(tr("No schedule loaded"), this);
    inputLabel->setWordWrap(true);
    inputLabel->setMinimumHeight(55);
    inputLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto *chooseDestination = new QPushButton(tr("Choose schedule.json destination…"), this);
    outputLabel = new QLabel(tr("No output destination selected"), this);
    outputLabel->setWordWrap(true);
    currentLabel = new QLabel(this); currentLabel->setWordWrap(true);
    nextLabel = new QLabel(this); nextLabel->setWordWrap(true);
    auto *controls = new QHBoxLayout;
    previousButton = new QPushButton(QStringLiteral("←"), this); previousButton->setToolTip(tr("Previous schedule entry"));
    nextButton = new QPushButton(QStringLiteral("→"), this); nextButton->setToolTip(tr("Next schedule entry"));
    publishButton = new QPushButton(tr("Publish schedule"), this);
    applyButton = new QPushButton(tr("Apply current to dashboard"), this);
    auto *mapButton = new QPushButton(tr("Configure dashboard mapping…"), this);
    controls->addWidget(previousButton); controls->addWidget(applyButton); controls->addWidget(nextButton); controls->addWidget(publishButton);
    layout->addWidget(mapButton);
    statusLabel = new QLabel(this); statusLabel->setWordWrap(true);
    layout->addWidget(open); layout->addWidget(sheet); layout->addWidget(autoPublishSheet); layout->addWidget(inputLabel);
    layout->addWidget(chooseDestination); layout->addWidget(outputLabel);
    auto *segments = new QHBoxLayout;
    segments->addWidget(currentLabel, 1);
    segments->addWidget(nextLabel, 1);
    layout->addLayout(segments);
    layout->addLayout(controls); layout->addWidget(statusLabel);
    connect(open, &QPushButton::clicked, this, [this] { chooseSchedule(); });
    connect(sheet, &QPushButton::clicked, this, [this] { chooseGoogleSheet(); });
    connect(chooseDestination, &QPushButton::clicked, this, [this] { chooseOutput(); });
    connect(previousButton, &QPushButton::clicked, this, [this] { moveSelection(-1); });
    connect(nextButton, &QPushButton::clicked, this, [this] { moveSelection(1); });
    connect(publishButton, &QPushButton::clicked, this, [this] { publish(); });
    connect(applyButton, &QPushButton::clicked, this, [this] { applyCurrent(); });
    connect(mapButton, &QPushButton::clicked, this, [this] { if (applyToLayout) applyToLayout(currentIndex >= 0 ? records.at(currentIndex) : QJsonObject(), true); });
    updateDisplay();
    if (!sheetUrl.isEmpty()) QTimer::singleShot(0, this, [this] { refreshGoogleSheet(); });
}

void ScheduleDialog::previousEntry()
{
    if (currentIndex < 0) { show(); raise(); activateWindow(); return; }
    moveSelection(-1);
}

void ScheduleDialog::nextEntry()
{
    if (currentIndex < 0) { show(); raise(); activateWindow(); return; }
    moveSelection(1);
}

void ScheduleDialog::applyCurrent()
{
    if (currentIndex >= 0 && applyToLayout) applyToLayout(records.at(currentIndex), false);
    else { show(); raise(); activateWindow(); }
}

void ScheduleDialog::setApplyToLayoutHandler(std::function<void(const QJsonObject &, bool)> handler)
{
    applyToLayout = std::move(handler);
    updateDisplay();
}

bool ScheduleDialog::readSchedule(const QString &path, QList<QJsonObject> *result, QString *error) const
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) { *error = tr("Cannot open schedule: %1").arg(file.errorString()); return false; }
    if (file.size() > 10 * 1024 * 1024) { *error = tr("Schedule exceeds the 10 MB limit."); return false; }
    const QByteArray bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) { *error = tr("Cannot read schedule: %1").arg(file.errorString()); return false; }
    QStringDecoder decoder(QStringDecoder::Utf8);
    QString text = decoder.decode(bytes);
    if (decoder.hasError()) { *error = tr("The schedule must be UTF-8 encoded."); return false; }
    if (text.startsWith(QChar(0xfeff))) text.remove(0, 1);
    QList<QStringList> rows;
    // Horaro's exported schedule uses semicolons and a Scheduled header.
    const QString firstLine = text.section(QLatin1Char('\n'), 0, 0);
    const bool horaroExport = firstLine.startsWith(QStringLiteral("Scheduled;"), Qt::CaseInsensitive)
        || firstLine.startsWith(QStringLiteral("\"Scheduled\";"), Qt::CaseInsensitive);
    if (!parseCsv(text, &rows, error, horaroExport ? QLatin1Char(';') : QLatin1Char(','))) return false;
    if (rows.isEmpty()) { *error = tr("The schedule is empty."); return false; }
    const QStringList header = rows.takeFirst();
    const QStringList required = {"scheduled_start", "game", "category", "system", "release_year", "estimate"};
    QStringList optional = {"players", "pronouns", "stream_platform"};
    for (int n=1; n<=4; ++n) {
        optional << QString("runner_%1").arg(n) << QString("runner_%1_pronouns").arg(n)
                 << QString("runner_%1_platform").arg(n) << QString("runner_%1_service").arg(n);
    }
    QSet<QString> names;
    for (const QString &name : header) {
        if (name.isEmpty() || name != name.trimmed() || names.contains(name)) {
            *error = tr("Header names must be unique, nonempty, and have no surrounding spaces."); return false;
        }
        names.insert(name);
    }
    // Match the documented columns in Oengus's native schedule CSV export.
    const QStringList oengusRequired = {"time", "runners", "game", "emulated", "category", "type", "console", "estimate", "setup_time", "custom_data"};
    bool oengusExport = true;
    for (const QString &name : oengusRequired)
        if (!names.contains(name)) oengusExport = false;
    QMap<QString, int> horaroMapping;
    if (horaroExport) {
        if (!mapHoraroColumns(header, const_cast<ScheduleDialog *>(this), &horaroMapping)) {
            *error = tr("Column mapping cancelled."); return false;
        }
        if (horaroMapping.value("game", -1) < 0 || horaroMapping.value("scheduled_start", -1) < 0) {
            *error = tr("Map at least the game and scheduled start columns."); return false;
        }
    }
    if (!oengusExport && !horaroExport) {
        for (const QString &name : required) {
            if (!names.contains(name)) { *error = tr("Missing required column: %1").arg(name); return false; }
        }
        if (!names.contains("players") && !names.contains("runner_1")) { *error = tr("Include either players or runner_1 in the schedule."); return false; }
    }
    for (qsizetype i = 0; i < rows.size(); ++i) {
        const QStringList row = rows.at(i);
        if (row.size() == 1 && row.first().isEmpty()) continue;
        if (row.size() != header.size()) { *error = tr("Record %1 has %2 fields; expected %3.").arg(i + 2).arg(row.size()).arg(header.size()); return false; }
        QJsonObject entry;
        for (qsizetype j = 0; j < header.size(); ++j) entry.insert(header.at(j), row.at(j));
        if (horaroExport) {
            for (const QString &field : required + optional) {
                const int column = horaroMapping.value(field, -1);
                if (column >= 0) entry.insert(field, row.at(column));
                else if (required.contains(field)) entry.insert(field, QString());
            }
            const QString timestamp = entry.value("scheduled_start").toString();
            const QDateTime parsed = QDateTime::fromString(timestamp, Qt::RFC2822Date);
            if (parsed.isValid()) entry.insert("scheduled_start", parsed.toString(Qt::ISODate));
        } else if (oengusExport) {
            // Keep every source column and expose mapped fields under the common keys.
            entry.insert("scheduled_start", entry.value("time"));
            entry.insert("players", entry.value("runners"));
            entry.insert("system", entry.value("console"));
            for (const QString &field : required)
                if (!entry.contains(field)) entry.insert(field, QString());
            if (entry.value("time").toString().trimmed().isEmpty()) {
                *error = tr("Oengus record %1 has no scheduled time.").arg(i + 2); return false;
            }
        } else if (entry.value("game").toString().trimmed().isEmpty()) {
            // Skip empty schedule slots, including preformatted spreadsheet rows.
            // Continue reading so a blank row does not hide later entries.
            continue;
        }
        // Legacy combined runners stay intact; do not guess how names are separated.
        if (!entry.contains("runner_1") && entry.contains("players")) entry.insert("runner_1", entry.value("players"));
        if (!entry.contains("runner_1_pronouns") && entry.contains("pronouns")) entry.insert("runner_1_pronouns", entry.value("pronouns"));
        if (!entry.contains("runner_1_service") && entry.contains("stream_platform")) {
            const QString service=entry.value("stream_platform").toString().trimmed().toLower();
            if (service == "twitch" || service == "youtube" || service == "kick" || service.isEmpty()) entry.insert("runner_1_service", service);
        }
        result->append(entry);
    }
    if (result->isEmpty()) { *error = tr("The schedule contains no entries."); return false; }
    return true;
}

void ScheduleDialog::chooseSchedule()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Open schedule"), inputPath, tr("CSV files (*.csv);;All files (*)"));
    if (path.isEmpty()) return;
    QList<QJsonObject> loaded;
    QString error;
    if (!readSchedule(path, &loaded, &error)) { statusLabel->setText(tr("Schedule not loaded: %1").arg(error)); return; }
    refreshTimer->stop(); sheetUrl.clear();
    PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("Schedule")); saved.remove("sheetUrl");
    if (activeReply) activeReply->abort();
    records = loaded; inputPath = path; currentIndex = 0;
    statusLabel->setText(tr("Schedule loaded. Select an output destination and publish."));
    updateDisplay();
}

void ScheduleDialog::chooseGoogleSheet()
{
    bool ok = false;
    const QString entered = QInputDialog::getText(this, tr("Google Sheets"),
        tr("Paste a Google Sheets share/edit link or published CSV link. Select the desired tab before copying its link. The sheet must be accessible without signing in."), QLineEdit::Normal, sheetUrl, &ok).trimmed();
    if (!ok || entered.isEmpty()) return;
    QString conversionError;
    const QString csvUrl = googleSheetCsvUrl(entered, &conversionError);
    if (csvUrl.isEmpty()) { statusLabel->setText(conversionError); return; }
    if (activeReply) { statusLabel->setText(tr("Wait for the current download to finish.")); return; }
    // Keep the current schedule until a new source is successfully downloaded.
    refreshTimer->stop();
    sheetUrl = csvUrl;
    PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("Schedule")); saved.setValue("sheetUrl", sheetUrl);
    refreshGoogleSheet();
}

void ScheduleDialog::refreshGoogleSheet()
{
    if (sheetUrl.isEmpty() || activeReply) return;
    const QString requestedUrl = sheetUrl;
    QNetworkRequest request{QUrl(requestedUrl)};
    request.setTransferTimeout(15000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    activeReply = network->get(request);
    connect(activeReply, &QNetworkReply::finished, this, [this, requestedUrl] {
        QNetworkReply *reply = activeReply;
        activeReply = nullptr;
        if (!reply) return;
        reply->deleteLater();
        if (requestedUrl != sheetUrl) return;
        if (reply->error() != QNetworkReply::NoError) {
            statusLabel->setText(tr("Google Sheet refresh failed: %1. Check that the sheet is accessible without signing in, or publish it to the web.").arg(reply->errorString())); return;
        }
        const QByteArray data = reply->readAll();
        const QString contentType = reply->header(QNetworkRequest::ContentTypeHeader).toString();
        if (contentType.contains(QStringLiteral("text/html"), Qt::CaseInsensitive)) {
            statusLabel->setText(tr("Google returned a webpage instead of CSV. Check sharing permissions or publish the sheet to the web.")); return;
        }
        if (data.size() > 10 * 1024 * 1024) { statusLabel->setText(tr("Google Sheet exceeds 10 MB.")); return; }
        QTemporaryFile temporary;
        if (!temporary.open() || temporary.write(data) != data.size() || !temporary.flush()) {
            statusLabel->setText(tr("Could not stage the downloaded schedule.")); return;
        }
        const QString temporaryPath = temporary.fileName();
        temporary.close();
        QList<QJsonObject> loaded;
        QString error;
        if (!readSchedule(temporaryPath, &loaded, &error)) {
            statusLabel->setText(tr("Google Sheet not loaded: %1").arg(error)); return;
        }
        const bool sameSource = inputPath == requestedUrl;
        int selected = 0;
        if (sameSource && currentIndex >= 0) {
            const QJsonObject current = records.at(currentIndex);
            int matches = 0;
            for (int i = 0; i < loaded.size(); ++i) {
                if (loaded.at(i).value("game") == current.value("game") &&
                    loaded.at(i).value("scheduled_start") == current.value("scheduled_start")) {
                    selected = i; ++matches;
                }
            }
            if (matches != 1) {
                // A changed title or time can still identify the row by its unchanged field.
                int candidate = -1, candidates = 0;
                const QString oldGame = current.value("game").toString().trimmed();
                const QString oldStart = current.value("scheduled_start").toString().trimmed();
                for (int i = 0; i < loaded.size(); ++i) {
                    const QString newGame = loaded.at(i).value("game").toString().trimmed();
                    const QString newStart = loaded.at(i).value("scheduled_start").toString().trimmed();
                    if ((!oldStart.isEmpty() && oldStart == newStart) || (!oldGame.isEmpty() && oldGame == newGame)) { candidate = i; ++candidates; }
                }
                if (candidates != 1) {
                    refreshTimer->stop();
                    statusLabel->setText(tr("Refresh stopped: the current entry no longer uniquely matches a sheet row. Reconnect the sheet and review the selection.")); return;
                }
                selected = candidate;
            }
        }
        records = loaded; inputPath = requestedUrl; currentIndex = selected;
        refreshTimer->start();
        updateDisplay();
        if (sameSource && autoPublishSheet->isChecked() && !outputPath.isEmpty())
            publish();
        else
            statusLabel->setText(tr("Google Sheet refreshed; press Publish schedule to send the updated data to the overlay."));
    });
}

void ScheduleDialog::chooseOutput()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Select schedule output"), outputPath.isEmpty() ? QStringLiteral("schedule.json") : outputPath, tr("JSON files (*.json)"));
    if (path.isEmpty()) return;
    const QString actual = path.endsWith(".json", Qt::CaseInsensitive) ? path : path + ".json";
    // Prevent accidental overwrite of the source or StreamControl's primary output.
    if ((!inputPath.isEmpty() && QFileInfo(actual) == QFileInfo(inputPath)) ||
        QFileInfo(actual).fileName().compare(QStringLiteral("streamcontrol.json"), Qt::CaseInsensitive) == 0) {
        statusLabel->setText(tr("Choose a separate output file, not the schedule CSV or streamcontrol.json.")); return;
    }
    outputPath = actual;
    PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("Schedule")); saved.setValue("outputPath", outputPath);
    statusLabel->setText(tr("Output selected. Press Publish schedule."));
    updateDisplay();
}

void ScheduleDialog::moveSelection(int delta)
{
    const int candidate = currentIndex + delta;
    if (candidate < 0 || candidate >= records.size()) return;
    currentIndex = candidate;
    updateDisplay();
    if (outputPath.isEmpty())
        statusLabel->setText(tr("Selection changed. Choose an output destination to publish."));
    else
        publish();
}

void ScheduleDialog::publish()
{
    if (currentIndex < 0 || outputPath.isEmpty()) return;
    if (QFileInfo(outputPath) == QFileInfo(inputPath)) {
        statusLabel->setText(tr("Publish failed: the output is the schedule source file.")); return;
    }
    QJsonArray upcoming;
    for (qsizetype i = currentIndex + 1; i < records.size(); ++i) upcoming.append(records.at(i));
    QJsonObject output;
    output.insert("version", 1);
    output.insert("current_index", currentIndex);
    output.insert("previous", currentIndex > 0 ? QJsonValue(records.at(currentIndex - 1)) : QJsonValue(QJsonValue::Null));
    output.insert("current", records.at(currentIndex));
    output.insert("upcoming", upcoming);
    QSaveFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly)) { statusLabel->setText(tr("Publish failed: %1").arg(file.errorString())); return; }
    const QByteArray data = QJsonDocument(output).toJson(QJsonDocument::Indented);
    if (file.write(data) != data.size()) { statusLabel->setText(tr("Publish failed: %1").arg(file.errorString())); file.cancelWriting(); return; }
    if (!file.commit()) { statusLabel->setText(tr("Publish failed: %1").arg(file.errorString())); return; }
    statusLabel->setText(tr("Schedule published to %1").arg(outputPath));
}

void ScheduleDialog::updateDisplay()
{
    inputLabel->setText(inputPath.isEmpty() ? tr("No schedule loaded") : tr("Schedule: %1").arg(inputPath));
    outputLabel->setText(outputPath.isEmpty() ? tr("No output destination selected") : tr("Output: %1").arg(outputPath));
    currentLabel->setText(currentIndex < 0 ? tr("Current: none") : tr("Current (%1 of %2): %3").arg(currentIndex + 1).arg(records.size()).arg(entryLabel(records.at(currentIndex))));
    nextLabel->setText(currentIndex >= 0 && currentIndex + 1 < records.size() ? tr("Next: %1").arg(entryLabel(records.at(currentIndex + 1))) : tr("Next: none"));
    previousButton->setEnabled(currentIndex > 0);
    nextButton->setEnabled(currentIndex >= 0 && currentIndex + 1 < records.size());
    publishButton->setEnabled(currentIndex >= 0 && !outputPath.isEmpty());
    applyButton->setEnabled(currentIndex >= 0 && bool(applyToLayout));
}

QJsonObject ScheduleDialog::remoteState() const
{
    QJsonArray upcoming;
    if (currentIndex >= 0) for (int i = currentIndex + 1; i < records.size(); ++i) upcoming.append(records.at(i));
    QJsonObject result;
    result.insert("loaded", currentIndex >= 0);
    result.insert("index", currentIndex);
    result.insert("count", int(records.size()));
    result.insert("previous", currentIndex > 0 ? QJsonValue(records.at(currentIndex - 1)) : QJsonValue(QJsonValue::Null));
    result.insert("current", currentIndex >= 0 ? QJsonValue(records.at(currentIndex)) : QJsonValue(QJsonValue::Null));
    result.insert("upcoming", upcoming);
    result.insert("hasOutput", !outputPath.isEmpty());
    result.insert("status", statusLabel->text());
    return result;
}

QString ScheduleDialog::remoteAction(const QString &action)
{
    if (currentIndex < 0) return tr("Load a schedule in StreamControl first.");
    if (action == "previous") { if (currentIndex <= 0) return tr("Already at the first entry."); moveSelection(-1); }
    else if (action == "next") { if (currentIndex + 1 >= records.size()) return tr("Already at the last entry."); moveSelection(1); }
    else if (action == "publish") { if (outputPath.isEmpty()) return tr("Choose the schedule output file in StreamControl first."); publish(); }
    else if (action == "apply") {
        if (!applyToLayout) return tr("Schedule mapping is unavailable.");
        setProperty("scRemoteError", QString()); setProperty("scRemoteApply", true);
        applyToLayout(records.at(currentIndex), false);
        setProperty("scRemoteApply", false);
        return property("scRemoteError").toString();
    } else return tr("Unknown schedule action.");
    if ((action == "previous" || action == "next") && outputPath.isEmpty()) return tr("Selection changed; choose the schedule output file in StreamControl to publish.");
    if (statusLabel->text().startsWith(tr("Publish failed:"))) return statusLabel->text();
    return QString();
}
