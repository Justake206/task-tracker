#include "logger.h"
// QDateTime — для временной метки.
#include <QDateTime>
// QDir — создание каталога.
#include <QDir>
// QFile — запись в файл.
#include <QFile>
// QMutex / QMutexLocker — потокобезопасность (ЛР15).
#include <QMutex>
#include <QMutexLocker>
// QStringConverter — кодировка UTF-8 для QTextStream (ЛР14).
#include <QStringConverter>
// QTextStream — запись текста в файл.
#include <QTextStream>
// cstdio / cstdlib — консольный вывод и аварийное завершение.
#include <cstdio>
#include <cstdlib>

namespace {
    QFile* g_file = nullptr;       // Файл журнала (глобальный).
    QMutex g_mutex;                // Мьютекс для защиты доступа к файлу.
    QString g_path;                // Путь к файлу журнала.
    constexpr qint64 kMaxBytes = 1024 * 1024; // Предел размера до ротации.
}

QString Logger::levelName(QtMsgType type)
{
    // ЛР15: уровни логирования Qt.
    switch (type) {
    case QtDebugMsg:    return QStringLiteral("ОТЛАДКА");
    case QtInfoMsg:     return QStringLiteral("СВЕДЕНИЕ");
    case QtWarningMsg:  return QStringLiteral("ПРЕДУПРЕЖДЕНИЕ");
    case QtCriticalMsg: return QStringLiteral("ОТКАЗ");
    case QtFatalMsg:    return QStringLiteral("АВАРИЯ");
    }
    return QStringLiteral("НЕИЗВЕСТНО");
}

QString Logger::filePath()
{
    return g_path;
}

bool Logger::install(const QString& directory, QString* error)
{
    if (!QDir().mkpath(directory)) {
        if (error)
            *error = QStringLiteral("Не удалось создать каталог журнала: %1").arg(directory);
        return false;
    }

    g_path = QDir(directory).filePath(QStringLiteral("app.log"));
    g_file = new QFile(g_path);
    if (!g_file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        if (error)
            *error = QStringLiteral("Не удалось открыть журнал: %1").arg(g_file->errorString());
        delete g_file;
        g_file = nullptr;
        return false;
    }

    qInstallMessageHandler(&Logger::messageHandler);
    return true;
}

void Logger::shutdown()
{
    qInstallMessageHandler(nullptr); // Возврат к обработчику по умолчанию.
    QMutexLocker locker(&g_mutex);
    if (g_file) {
        g_file->close();
        delete g_file;
        g_file = nullptr;
    }
}

void Logger::messageHandler(QtMsgType type,
    const QMessageLogContext& context,
    const QString& message)
{
    // Формируем строку: время + уровень + текст + контекст.
    const QString stamp = QDateTime::currentDateTime()
        .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
    const QString fileName = QString::fromUtf8(context.file ? context.file : "неизвестно");
    const QString functionName = QString::fromUtf8(context.function ? context.function : "неизвестно");

    QString line = stamp;
    line += QStringLiteral(" ") + levelName(type) + QStringLiteral(" ");
    line += message;
    line += QStringLiteral(" | ") + fileName + QLatin1Char(':') + QString::number(context.line);
    line += QStringLiteral(" | ") + functionName;

    // ЛР15: в консоль — проблемы в stderr, остальное в stdout.
    const bool isProblem = (type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg);
    std::FILE* stream = isProblem ? stderr : stdout;
    // Консоль Windows разбирает вывод в системной кодировке, а не в UTF-8.
    const QByteArray consoleBytes = line.toLocal8Bit();
    std::fprintf(stream, "%s\n", consoleBytes.constData());
    std::fflush(stream);

    QMutexLocker locker(&g_mutex);
    if (!g_file)
        return;

    // ЛР15: ротация при превышении предела.
    if (g_file->size() > kMaxBytes) {
        g_file->close();
        const QString archive = g_path + QStringLiteral(".1");
        QFile::remove(archive);
        QFile::rename(g_path, archive);
        g_file->setFileName(g_path);
        if (!g_file->open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            delete g_file;
            g_file = nullptr;
            return;
        }
    }

    // В файл пишем в UTF-8: он читается в любом редакторе.
    QTextStream out(g_file);
    out.setEncoding(QStringConverter::Utf8);
    out << line << '\n';
    out.flush(); // Сброс буфера: иначе при аварии последние строки потеряются.

    if (type == QtFatalMsg) {
        g_file->close();
        std::abort();
    }
}