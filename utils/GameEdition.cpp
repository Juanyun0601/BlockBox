/**
 * @file   GameEdition.cpp
 * @brief  游戏版本枚举相关的文案、图标与配色
 * @author BlockBox Team
 * @date   2026-12-04
 */
#include "GameEdition.h"

#include <QCoreApplication>

namespace {
QString editionTr(const char *text)
{
    return QCoreApplication::translate("GameEdition", text);
}
} // namespace

QString GameEditionInfo::name(GameEdition edition)
{
    switch (edition) {
    case GameEdition::Bedrock:
        return editionTr("基岩版");
    case GameEdition::Rust:
        return editionTr("Rust版");
    case GameEdition::Java:
    default:
        return editionTr("Java版");
    }
}

QString GameEditionInfo::description(GameEdition edition)
{
    switch (edition) {
    case GameEdition::Bedrock:
        return editionTr("微软商店的基岩版游戏，资源包、附加包与联机都在这里。");
    case GameEdition::Rust:
        return editionTr("Horizon 社区重制版：装好运行时、准备资源后就能启动，仍属实验性功能。");
    case GameEdition::Java:
    default:
        return editionTr("原版与模组生态的默认版本，实例、整合包与账户都在这里。");
    }
}

QString GameEditionInfo::iconPath(GameEdition edition)
{
    switch (edition) {
    case GameEdition::Bedrock:
        return QStringLiteral(":/Images/Icons/edition_bedrock.svg");
    case GameEdition::Rust:
        return QStringLiteral(":/Images/Icons/edition_rust.svg");
    case GameEdition::Java:
    default:
        return QStringLiteral(":/Images/Icons/edition_java.svg");
    }
}

QColor GameEditionInfo::accentColor(GameEdition edition)
{
    switch (edition) {
    case GameEdition::Bedrock:
        return QColor(QStringLiteral("#06B6D4"));
    case GameEdition::Rust:
        return QColor(QStringLiteral("#EA580C"));
    case GameEdition::Java:
    default:
        return QColor(QStringLiteral("#10B981"));
    }
}

bool GameEditionInfo::isExperimental(GameEdition edition)
{
    return edition != GameEdition::Java;
}

QString GameEditionInfo::key(GameEdition edition)
{
    switch (edition) {
    case GameEdition::Bedrock:
        return QStringLiteral("bedrock");
    case GameEdition::Rust:
        return QStringLiteral("rust");
    case GameEdition::Java:
    default:
        return QStringLiteral("java");
    }
}

GameEdition GameEditionInfo::fromKey(const QString &key)
{
    const QString normalized = key.trimmed().toLower();
    if (normalized == QLatin1String("bedrock"))
        return GameEdition::Bedrock;
    if (normalized == QLatin1String("rust"))
        return GameEdition::Rust;
    return GameEdition::Java;
}
