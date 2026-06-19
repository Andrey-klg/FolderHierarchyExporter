#ifndef CONVERTER_H
#define CONVERTER_H

#include <QString>
#include <QtGlobal>

enum class ByteUnit {
    Bytes,
    Kilobytes,
    Megabytes,
    Gigabytes,
    Terabytes
};

struct ByteSize {
    ByteSize(const double &value, const ByteUnit unit) :
       value_(value), unit_(unit) {}

    double value_ = 0.0;
    ByteUnit unit_ = ByteUnit::Bytes;
};

inline double bytesToUnit(qint64 bytes, ByteUnit unit) {
    static constexpr double k = 1024.0;
    switch (unit) {
    case ByteUnit::Bytes:     return static_cast<double>(bytes);
    case ByteUnit::Kilobytes: return bytes / k;
    case ByteUnit::Megabytes: return bytes / (k * k);
    case ByteUnit::Gigabytes: return bytes / (k * k * k);
    case ByteUnit::Terabytes: return bytes / (k * k * k * k);
    }
    return static_cast<double>(bytes);
}

inline ByteSize convertBytes(qint64 bytes) {
    static constexpr qint64 k = 1024;
    if (bytes < k) {
        return {static_cast<double>(bytes), ByteUnit::Bytes};
    }
    if (bytes < k * k) {
        return {bytes / 1024.0, ByteUnit::Kilobytes};
    }
    if (bytes < qint64(k) * k * k) {
        return {bytes / (1024.0 * 1024.0), ByteUnit::Megabytes};
    }
    if (bytes < qint64(k) * k * k * k) {
        return {bytes / (1024.0 * 1024.0 * 1024.0), ByteUnit::Gigabytes};
    }

    return {bytes / (1024.0 * 1024.0 * 1024.0 * 1024.0), ByteUnit::Terabytes};
}

inline QString unitToString(ByteUnit unit) {
    switch (unit) {
        case ByteUnit::Bytes:     return QStringLiteral("Б");
        case ByteUnit::Kilobytes: return QStringLiteral("КБ");
        case ByteUnit::Megabytes: return QStringLiteral("МБ");
        case ByteUnit::Gigabytes: return QStringLiteral("ГБ");
        case ByteUnit::Terabytes: return QStringLiteral("ТБ");
    }

    return QStringLiteral("B");
}

inline QString formatBytes(qint64 bytes, int precision = 2) {
    const ByteSize size = convertBytes(bytes);

    if (bytes < 1024) { precision = 0; }

    return QStringLiteral("%1 %2")
        .arg(size.value_, 0, 'f', precision)
        .arg(unitToString(size.unit_));
}

#endif // CONVERTER_H
