#include <QApplication>
#include <QMainWindow>

#include "widget/chatform.h"
#include "core/core.h"
#include "model/chat.h"
#include "persistence/settings.h"
#include "persistence/profile.h"
#include "model/friend.h"

class Bootstrapper : public QObject, public IBootstrapListGenerator
{
public:
    QList<DhtServer> getBootstrapNodes() override
    {
        QList<DhtServer> nodes;
        // In a real application, you would load this from the nodes.json file.
        // For this example, we'll just add one node.
        DhtServer node;
        node.ipv4 = "192.254.75.98";
        node.udpPort = 33445;
        node.publicKey = "788236D34978D1D5B22BF071495A3A5436B6A15346A53F338F04891549529944";
        node.statusTcp = true;
        node.tcpPorts = {33445};
        node.statusUdp = true;
        nodes.append(node);
        return nodes;
    }
};


int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Basic setup for the core
    Settings settings;
    Bootstrapper bootstrapper;
    auto toxcore_or_error = Core::makeToxCore(QByteArray(), settings, bootstrapper);
    if (!toxcore_or_error.first) {
        qCritical() << "Failed to create toxcore";
        return 1;
    }
    ToxCorePtr core = std::move(toxcore_or_error.first);
    core->start();

    // Create a dummy friend and chat to display the ChatForm
    ToxPk pk;
    Friend f(0, pk, "Test Friend", Status::Status::Online, "Test Status", 0, QDateTime::currentDateTime(), false, false, settings);
    Chat chat(&f);

    QMainWindow w;
    ChatForm *chatForm = new ChatForm(chat);
    w.setCentralWidget(chatForm);
    w.show();

    return a.exec();
}
