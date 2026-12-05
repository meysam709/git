#include "Models/FileSystem.h"
#include "Models/Repository.h"
#include "Views/TerminalView.h"
#include "Controllers/CommandController.h"

int main() {
    FileSystem fileSystem;
    Repository repository(fileSystem);
    TerminalView view;
    CommandController controller(fileSystem, repository, view);

    controller.run();

    return 0;
}
