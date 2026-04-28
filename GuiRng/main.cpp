#include "mainwindow.h"
#include "gui_helps.h"
#include "welcome_dialog.h"

#include <QApplication>
#include <QtPlugin>

#include <UnderKit/quanlogger.h>

#if defined(_MSC_VER)
#pragma comment(linker, "/SUBSYSTEM:windows /ENTRY:mainCRTStartup")
Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)
#endif

int main(int argc, char *argv[])
{
    static const char ENV_VAR_QT_DEVICE_PIXEL_RATIO[] = "QT_DEVICE_PIXEL_RATIO";
    if (!qEnvironmentVariableIsSet(ENV_VAR_QT_DEVICE_PIXEL_RATIO)
            && !qEnvironmentVariableIsSet("QT_AUTO_SCREEN_SCALE_FACTOR")
            && !qEnvironmentVariableIsSet("QT_SCALE_FACTOR")
            && !qEnvironmentVariableIsSet("QT_SCREEN_SCALE_FACTORS"))
    {
        QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    }

    QApplication a(argc, argv);

    quanlog::AppendConsoleSink();
    quanlog::InitSyncLogger("GuiRng");
    quanlog::SetLevel(quanlog::level::trace);

    try
    {
        qotlabs::guirng::WelcomeDialog dlg;
        dlg.exec();
        if(dlg.result() == 0)
        {
            return 0;
        }

        qotlabs::guirng::MainWindow w;

        w.CreateBridge(dlg.GetUsb());
        w.show();

        return a.exec();
    }
    catch (const std::exception& ex)
    {
        quanlog::error(ex.what());
        qotlabs::guirng::ShowCriticalError( ex.what() );
        return -1;
    }

    return a.exec();
}
