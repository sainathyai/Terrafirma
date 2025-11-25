#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <string>
#include <thread>
#include <atomic>
#include <vector>
#include <mutex>

class Application;

class WebServer {
public:
    WebServer(int port, Application* app);
    ~WebServer();
    
    bool start();
    void stop();
    bool isRunning() const { return running_; }
    
    void updateFrame(const std::vector<uint8_t>& frameData, int width, int height);
    
private:
    void serverLoop();
    void handleRequest(int clientSocket, const std::string& request);
    
    std::string getHTMLPage();
    std::string getWebGLPage();
    std::string getThreeJSPage();
    
    int port_;
    Application* app_;
    int serverSocket_;
    std::thread serverThread_;
    std::atomic<bool> running_;
    
    std::vector<uint8_t> frameBuffer_;
    int frameWidth_;
    int frameHeight_;
    std::mutex frameMutex_;
};

#endif
