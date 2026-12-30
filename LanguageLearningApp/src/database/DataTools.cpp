#include "Database.h"
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>

static const QStringList kColumns = {"word", "translation", "pronunciation", "part_of_speech", "example_sentence",
    "example_translation", "explanation", "language", "level", "notes"};

static bool parseCsv(const QString &text, QList<QStringList> &rows) {
    const QString header = text.section('\n', 0, 0);
    const QChar separator = header.contains(';') && !header.contains(',') ? ';' : ','; // Excel locales
    QStringList row;
    QString field;
    bool quoted = false;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar c = text[i];
        if (quoted) {
            if (c != '"') field += c;
            else if (i + 1 < text.size() && text[i + 1] == '"') { field += c; ++i; }
            else quoted = false;
        } else if (c == '"' && field.isEmpty()) quoted = true;
        else if (c == separator) { row << field; field.clear(); }
        else if (c == '\n') { row << field; field.clear(); if (row.join("").size()) rows << row; row.clear(); }
        else if (c != '\r') field += c;
    }
    if (!field.isEmpty() || !row.isEmpty()) rows << (row << field);
    return !quoted;
}

static bool sameFile(const QString &a, const QString &b) {
    return QFileInfo(a).absoluteFilePath() == QFileInfo(b).absoluteFilePath();
}

void Database::close() {
    const QString name = m_db.connectionName();
    m_db = {};
    if (!name.isEmpty()) QSqlDatabase::removeDatabase(name);
}

QString Database::exportCsv(const QString &path, const QString &language) {
    if (sameFile(path, m_path)) return "Выберите другое имя файла.";
    QString text = kColumns.join(',') + "\r\n";
    const auto list = cards(language, "", 0);
    for (const auto &item : list) {
        auto card = item.toMap();
        card["language"] = language;
        QStringList row;
        for (const auto &key : kColumns)
            row << '"' + card[key].toString().replace('"', "\"\"") + '"';
        text += row.join(',') + "\r\n";
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return "Ошибка экспорта: " + file.errorString();
    file.write("\xEF\xBB\xBF" + text.toUtf8());
    return file.commit() ? QString("Экспортировано слов: %1").arg(list.size()) : "Ошибка экспорта: " + file.errorString();
}

QString Database::importCsv(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return "Не удалось открыть файл: " + file.errorString();
    QString text = QString::fromUtf8(file.readAll());
    if (text.startsWith(QChar(0xFEFF))) text.remove(0, 1);
    QList<QStringList> rows;
    if (!parseCsv(text, rows) || rows.isEmpty() || !rows[0].contains("word")
        || !rows[0].contains("translation") || !rows[0].contains("language"))
        return "Неверный CSV. Нужны столбцы word, translation и language.";
    const QStringList header = rows.takeFirst();
    const auto key = [](const QVariantMap &c) {
        return (c["language"].toString() + '\n' + c["word"].toString().trimmed() + '\n'
                + c["translation"].toString().trimmed()).toCaseFolded();
    };
    QSet<QString> known;
    for (const auto &language : languages()) {
        const QString code = language.toMap()["code"].toString();
        for (const auto &item : cards(code, "", 0)) {
            auto card = item.toMap();
            card["language"] = code;
            known << key(card);
        }
    }
    int added = 0, duplicates = 0, invalid = 0;
    m_db.transaction();
    for (const auto &row : rows) {
        QVariantMap card;
        for (int i = 0; i < header.size(); ++i) card[header[i]] = row.value(i);
        card["language"] = card["language"].toString().trimmed().toLower();
        const QString level = card["level"].toString().trimmed().toUpper();
        card["level"] = level.isEmpty() ? QString("A1") : level;
        if (known.contains(key(card))) ++duplicates;
        else if (addCard(card) < 0) ++invalid;
        else { known << key(card); ++added; }
    }
    if (!m_db.commit()) { m_db.rollback(); return "Импорт не выполнен. Ничего не добавлено."; }
    m_error.clear();
    return QString("Импортировано: %1. Пропущено дубликатов: %2. Строк с ошибками: %3.").arg(added).arg(duplicates).arg(invalid);
}

QString Database::backup(const QString &path) {
    if (sameFile(path, m_path)) return "Выберите другое имя файла.";
    const QString temp = path + ".tmp";
    QFile::remove(temp);
    if (!exec("VACUUM INTO ?", {temp})) return "Не удалось сохранить копию: " + m_error;
    QFile::remove(path);
    return QFile::rename(temp, path) ? "Резервная копия сохранена." : "Не удалось сохранить копию.";
}

QString Database::restore(const QString &source) {
    if (sameFile(source, m_path)) return "Это рабочая база данных.";
    bool valid = false;
    {
        auto check = QSqlDatabase::addDatabase("QSQLITE", "check");
        check.setDatabaseName(source);
        check.setConnectOptions("QSQLITE_OPEN_READONLY");
        if (check.open()) {
            QSqlQuery q(check);
            valid = q.exec("PRAGMA user_version") && q.next() && (q.value(0).toInt() == 1 || q.value(0).toInt() == 2)
                    && q.exec("PRAGMA integrity_check") && q.next() && q.value(0).toString() == "ok"
                    && q.exec("SELECT id FROM flashcards LIMIT 1");
        }
    }
    QSqlDatabase::removeDatabase("check");
    if (!valid) return "Этот файл не является резервной копией программы.";
    const QString safety = m_path + ".before-restore";
    close();
    QFile::remove(safety);
    if (!QFile::rename(m_path, safety)) { open(m_path); return "Восстановление не выполнено. Данные не изменены."; }
    if (QFile::copy(source, m_path)) {
        QFile::setPermissions(m_path, QFile::ReadOwner | QFile::WriteOwner);
        if (open(m_path)) return "Данные восстановлены.";
        close();
    }
    QFile::remove(m_path);
    QFile::rename(safety, m_path);
    open(m_path);
    return "Восстановление не выполнено. Данные не изменены.";
}

QVariantMap Database::dashboard(const QString &language, const QDate &today) const {
    QSqlQuery q(m_db);
    q.prepare("SELECT substr(h.reviewed_at,1,10), COUNT(*), SUM(h.rating>0), COUNT(DISTINCT f.id) FROM review_history h "
              "JOIN flashcards f ON f.id=h.flashcard_id JOIN languages l ON l.id=f.language_id WHERE l.code=? GROUP BY 1");
    q.addBindValue(language);
    QHash<QString, int> perDay;
    int reviews = 0, correct = 0, cardsToday = 0;
    if (run(q))
        while (q.next()) {
            perDay[q.value(0).toString()] = q.value(1).toInt();
            reviews += q.value(1).toInt();
            correct += q.value(2).toInt();
            if (q.value(0).toString() == today.toString(Qt::ISODate)) cardsToday = q.value(3).toInt();
        }
    int streak = 0;
    for (QDate d = perDay.contains(today.toString(Qt::ISODate)) ? today : today.addDays(-1);
         perDay.contains(d.toString(Qt::ISODate)); d = d.addDays(-1))
        ++streak;
    QVariantList week, month;
    for (int i = 29; i >= 0; --i) {
        const int n = perDay.value(today.addDays(-i).toString(Qt::ISODate));
        month << n;
        if (i < 7) week << n;
    }
    q.prepare("SELECT COUNT(*), SUM(r.learning_status='new'), SUM(r.learning_status='learned') FROM review_data r "
              "JOIN flashcards f ON f.id=r.flashcard_id JOIN languages l ON l.id=f.language_id WHERE l.code=?");
    q.addBindValue(language);
    if (!run(q) || !q.next()) return {};
    return {{"total", q.value(0).toInt()}, {"fresh", q.value(1).toInt()}, {"learned", q.value(2).toInt()},
            {"reviews", reviews}, {"percent", reviews ? qRound(100.0 * correct / reviews) : 0},
            {"streak", streak}, {"cardsToday", cardsToday}, {"week", week}, {"month", month}};
}
