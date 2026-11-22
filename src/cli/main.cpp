#include "console_client.h"

int main() {
    ConsoleClient client(std::cin, std::cout);
    client.run();
    return 0;
}
