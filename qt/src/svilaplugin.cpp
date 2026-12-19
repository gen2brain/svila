#include "svilastyle.h"

#include <QStylePlugin>

class SvilaStylePlugin : public QStylePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "svila.json")

public:
    QStyle *create(const QString &key) override
    {
        const QString k = key.toLower();
        if (k == QLatin1String("svila"))
            return new SvilaStyle(SvilaStyle::Scheme::Auto);
        if (k == QLatin1String("svila-light"))
            return new SvilaStyle(SvilaStyle::Scheme::Light);
        if (k == QLatin1String("svila-dark"))
            return new SvilaStyle(SvilaStyle::Scheme::Dark);
        return nullptr;
    }
};

#include "svilaplugin.moc"
