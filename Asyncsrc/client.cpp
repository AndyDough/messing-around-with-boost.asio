#include "TcpClient.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <TGUI/Backend/Renderer/SFML-Graphics/CanvasSFML.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>
#include <TGUI/Color.hpp>
#include <TGUI/TGUI.hpp>
#include <TGUI/Widgets/EditBox.hpp>
#include <exception>
#include <functional>
#include <iostream>
#include <thread>

void uiThread(TcpClient &client) {
  std::string msg;

  while (true) {
    std::cout << "msg (enter 0 to exit): ";
    std::getline(std::cin, msg);
    if (client.socket().is_open()) {
      if (msg == "0") {
        client.disconnect();
        break;
      } else {
        client.startWrite(msg, 1);
      }
    } else {
      std::cout << "Still Trying to connect to server\n";
    }
  }
}

void networkThread(boost::asio::io_context &io_context, TcpClient &tcpClient) {
  auto work_guard = boost::asio::make_work_guard(io_context);
  io_context.run();
}

bool runTest(tgui::BackendGui &gui) {

  auto background = tgui::CanvasSFML::create({800, 600});
  background->clear(tgui::Color::Black);
  // background->setSize({"100%", "100%"});
  gui.add(background);

  auto textInputBox = tgui::EditBox::create();
  textInputBox->setSize({"66%", "12%"});
  textInputBox->setPosition({"16%", "70%"});
  textInputBox->setDefaultText("Type Here->");
  gui.add(textInputBox);
  std::cout << "Text input box created and added" << std::endl;

  return true;
}

void getUserInput(tgui::EditBox::Ptr textInput) {
  std::cout << "Type here:" << textInput->getText() << std::endl;
}

int main(int argc, char *argv[]) {
  try {
    if (argc != 2) {
      std::cerr << "Usage: client <host ip>" << '\n';
      return 1;
    }
    std::string_view hostIP{argv[1]};
    boost::asio::io_context io_context;

    auto tcpClient = TcpClient::create(io_context, hostIP);

    std::cout << "created network thread\n";
    std::jthread networkBackground(networkThread, std::ref(io_context),
                                   std::ref(*tcpClient.get()));

    std::cout << "created gui window" << std::endl;
    sf::RenderWindow window{sf::VideoMode{{800, 600}}, "Chat Window"};

    tgui::Gui gui{window};

    auto background = tgui::CanvasSFML::create({800, 600});
    background->clear(tgui::Color::Black);
    background->setSize({"100%", "100%"});
    gui.add(background);

    auto textInputBox = tgui::EditBox::create();
    textInputBox->setSize({"66%", "8%"});
    textInputBox->setPosition({"16%", "70%"});
    textInputBox->setDefaultText("Type Here->");
    gui.add(textInputBox);

    // Main GUI loop
    while (true) {
      while (const std::optional event = window.pollEvent()) {
        gui.handleEvent(*event);

        if (event->is<sf::Event::Closed>()) {
          window.close();
        }
      }

      gui.draw();
      window.display();
    }

    networkBackground.join();

  } catch (std::exception &e) {
    std::cerr << e.what() << '\n';
  }

  return 0;
}
