#pragma once

#include "app_i18n.hpp"

#include <QDebug>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QString>
#include <utility>

namespace DatabaseInternal {

inline QString formatSqlError(const QString& context, const QSqlError& error) {
    const QString ctx = AppI18n::tr(context);
    const QString detail = error.text().trimmed();
    qWarning() << ctx << ':' << detail;
    return detail.isEmpty() ? ctx : (ctx + " (" + detail + ")");
}

struct ScopedTransaction {
    QSqlDatabase database;
    bool active{false};
    bool committed{false};

    explicit ScopedTransaction(QSqlDatabase db) : database(std::move(db)) { active = database.transaction(); }
    ~ScopedTransaction() {
        if (active && !committed && !database.rollback()) {
            qWarning() << "Rollback failed:" << database.lastError().text();
        }
    }
    ScopedTransaction(const ScopedTransaction&) = delete;
    ScopedTransaction& operator=(const ScopedTransaction&) = delete;

    bool commit() {
        if (!active) {
            return false;
        }
        committed = database.commit();
        if (committed) {
            active = false;
        }
        return committed;
    }
};

inline bool isValidHexColor(const QString& color) {
    static const QRegularExpression re(QStringLiteral(R"(\A#[0-9a-fA-F]{6}\z)"));
    return re.match(color).hasMatch();
}

} // namespace DatabaseInternal
