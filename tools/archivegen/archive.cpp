/* Copyright (C) 2026 The Qt Company Ltd.
 *
 * SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only WITH Qt-GPL-exception-1.0
*/

#include <errors.h>
#include <archivefactory.h>
#include <utils.h>

#include <QCoreApplication>
#include <QCommandLineParser>
#include <QDir>

#include <iostream>

using namespace QInstaller;

int main(int argc, char *argv[])
{
    try {
        QCoreApplication app(argc, argv);
#define QUOTE_(x) #x
#define QUOTE(x) QUOTE_(x)
        QCoreApplication::setApplicationVersion(QLatin1String(QUOTE(IFW_VERSION_STR)));
#undef QUOTE
#undef QUOTE_
        const QString archiveFormats = ArchiveFactory::supportedTypes().join(QLatin1Char('|'));
        QCommandLineParser parser;
        const QCommandLineOption help = parser.addHelpOption();
        const QCommandLineOption version = parser.addVersionOption();
        const QCommandLineOption format = QCommandLineOption(QStringList()
            << QLatin1String("f") << QLatin1String("format"),
            QCoreApplication::translate("archivegen",
                "%1\n"
                "Format for the archive. Defaults to 7z."
            ).arg(archiveFormats), QLatin1String("format"), QLatin1String("7z"));
        const QCommandLineOption compression = QCommandLineOption(QStringList()
            << QLatin1String("c") << QLatin1String("compression"),
            QCoreApplication::translate("archivegen",
                "0-22 (0 = no compression, 5 = IFW default, 22 = highest supported zstd "
                "level).\n"
                "Defaults to 5.\n"
                "Note: some formats do not support all the possible values, for example "
                "bzip2 compression only supports values from 1 to 9."
            ), QLatin1String("level"), QLatin1String("5"));
        const QCommandLineOption compressionAlgorithm = QCommandLineOption(QStringList()
            << QLatin1String("a") << QLatin1String("compression-algorithm"),
            QCoreApplication::translate("archivegen",
                "default|copy|deflate|bzip2|lzma|lzma1|lzma2|xz|zstd\n"
                "Compression algorithm for the archive. Defaults to the format "
                "specific backend default."
            ), QLatin1String("algorithm"), QLatin1String("default"));

        parser.addOption(format);
        parser.addOption(compression);
        parser.addOption(compressionAlgorithm);
        parser.addPositionalArgument(QLatin1String("archive"),
            QCoreApplication::translate("archivegen", "Compressed archive to create."));
        parser.addPositionalArgument(QLatin1String("sources"),
            QCoreApplication::translate("archivegen", "List of files and directories to compress."));

        parser.parse(app.arguments());
        if (parser.isSet(help)) {
            std::cout << parser.helpText() << std::endl;
            return EXIT_SUCCESS;
        }

        if (parser.isSet(version)) {
            parser.showVersion();
            return EXIT_SUCCESS;
        }

        const QStringList args = parser.positionalArguments();
        if (args.count() < 2) {
            std::cerr << QCoreApplication::translate("archivegen", "Wrong argument count. See "
                "'archivgen --help'.") << std::endl;
            return EXIT_FAILURE;
        }

        AbstractArchive::CompressionAlgorithm algorithm = AbstractArchive::Default;
        if (!AbstractArchive::parseCompressionAlgorithm(parser.value(compressionAlgorithm), &algorithm)) {
            throw QInstaller::Error(QCoreApplication::translate("archivegen",
                "Unknown compression algorithm \"%1\". See 'archivgen --help'.")
                .arg(parser.value(compressionAlgorithm)));
        }

        bool ok = false;
        const int value = parser.value(compression).toInt(&ok);
        const int maxLevel = AbstractArchive::maximumCompressionLevel(algorithm);
        if (!ok || value < 0 || value > maxLevel) {
            throw QInstaller::Error(QCoreApplication::translate("archivegen",
                "Unknown compression level \"%1\". See 'archivgen --help'.").arg(value));
        }

        QString archiveFilename = args[0];
        if (!ArchiveFactory::isSupportedType(archiveFilename))
             archiveFilename += QLatin1Char('.') + parser.value(format);

        QScopedPointer<AbstractArchive> archive(ArchiveFactory::instance().create(archiveFilename));
        if (!archive) {
            throw QInstaller::Error(QString::fromLatin1("Could not create handler "
                "object for archive \"%1\": \"%2\".").arg(archiveFilename, QLatin1String(Q_FUNC_INFO)));
        }
        archive->setCompressionAlgorithm(algorithm);
        archive->setCompressionLevel(AbstractArchive::CompressionLevel(value));
        if (archive->open(QIODevice::WriteOnly) && archive->create(args.mid(1)))
            return EXIT_SUCCESS;

        std::cerr << archive->errorString() << std::endl;
    } catch (const QInstaller::Error &e) {
        std::cerr << e.message() << std::endl;
    } catch (...) {
        std::cerr << QCoreApplication::translate("archivegen", "Unknown exception caught.")
            << std::endl;
    }
    return EXIT_FAILURE;
}
