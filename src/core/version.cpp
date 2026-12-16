#include "qwertyengine/version.h"

namespace qe {

QString versionString()
{
    return QStringLiteral("QwertyEngine %1").arg(QLatin1StringView(kVersion));
}

} // namespace qe
