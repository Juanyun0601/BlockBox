/**
 * @file   github_accelerator_stub.cpp
 * @brief  自检程序用的 GithubAccelerator 桩：不读设置、原样返回 URL，
 *         这样才能测出各下载节点的真实速度。
 */

#include "utils/GithubAccelerator.h"

GithubAccelerator *GithubAccelerator::m_instance = nullptr;

GithubAccelerator *GithubAccelerator::instance()
{
    if (!m_instance)
        m_instance = new GithubAccelerator();
    return m_instance;
}

GithubAccelerator::GithubAccelerator(QObject *parent)
    : QObject(parent)
    , m_enabled(false)
    , m_proxyIndex(0)
{
}

GithubAccelerator::~GithubAccelerator() = default;

bool GithubAccelerator::isEnabled() const { return false; }
void GithubAccelerator::setEnabled(bool) {}
QString GithubAccelerator::proxyUrl() const { return QString(); }
void GithubAccelerator::setProxyUrl(const QString &) {}
int GithubAccelerator::proxyIndex() const { return 0; }
void GithubAccelerator::setProxyIndex(int) {}
QStringList GithubAccelerator::availableProxies() const { return QStringList(); }
QString GithubAccelerator::accelerateUrl(const QString &originalUrl) const { return originalUrl; }
bool GithubAccelerator::isGithubUrl(const QString &) { return false; }
void GithubAccelerator::initProxies() {}
