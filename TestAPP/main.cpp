#include <iostream>

#include "TestGame.h"
#include "ClientAPI/API.h"

int main() {
    using namespace cgems;

    auto game = std::make_unique<test_logic::CTestGame>();

    client::api::CClient client({
        ._title = "CGems Engine",
        ._windowWidth = 1280,
        ._windowHeight = 720
    });

    client.run(std::move(game));
    return 0;
}
