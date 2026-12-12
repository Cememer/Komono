#include "debug/http_server.hpp"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cctype>
#include <cerrno>
#include <cstring>
#include <sstream>

#include <borealis/core/logger.hpp>

namespace komono::debug
{

namespace
{

using namespace std::chrono_literals;

constexpr size_t MAX_HEADER_SIZE = 8192;
constexpr auto ACCEPT_INTERVAL   = 50ms;
constexpr auto IO_INTERVAL       = 2ms;
constexpr auto REOPEN_INTERVAL   = 1000ms;
constexpr auto RECEIVE_TIMEOUT   = 3s;
constexpr auto SEND_TIMEOUT      = 10s;

#ifdef MSG_NOSIGNAL
constexpr int SEND_FLAGS = MSG_NOSIGNAL;
#else
constexpr int SEND_FLAGS = 0;
#endif

bool wouldBlock()
{
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
}

bool setNonBlocking(int socket)
{
    const int flags = fcntl(socket, F_GETFL, 0);
    return flags >= 0 && fcntl(socket, F_SETFL, flags | O_NONBLOCK) == 0;
}

int hexValue(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return lower >= 'a' && lower <= 'f' ? lower - 'a' + 10 : -1;
}

std::string urlDecode(const std::string& text)
{
    std::string result;
    for (size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] == '+')
            result += ' ';
        else if (text[i] == '%' && i + 2 < text.size() && hexValue(text[i + 1]) >= 0 && hexValue(text[i + 2]) >= 0)
        {
            result += static_cast<char>(hexValue(text[i + 1]) * 16 + hexValue(text[i + 2]));
            i += 2;
        }
        else
            result += text[i];
    }
    return result;
}

void parseTarget(const std::string& target, HttpRequest& request)
{
    const size_t question = target.find('?');
    request.path          = urlDecode(target.substr(0, question));
    if (question == std::string::npos)
        return;

    std::istringstream query(target.substr(question + 1));
    std::string item;
    while (std::getline(query, item, '&'))
    {
        if (item.empty())
            continue;
        const size_t equal = item.find('=');
        request.query[urlDecode(item.substr(0, equal))] =
            equal == std::string::npos ? std::string() : urlDecode(item.substr(equal + 1));
    }
}

bool parseRequest(const std::string& header, HttpRequest& request)
{
    std::istringstream stream(header);
    std::string line, target;
    if (!std::getline(stream, line) || !(std::istringstream(line) >> request.method >> target))
        return false;
    parseTarget(target, request);

    while (std::getline(stream, line))
    {
        const size_t colon = line.find(':');
        if (colon == std::string::npos)
            continue;
        std::string name = line.substr(0, colon);
        for (char& c : name)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        const size_t begin = line.find_first_not_of(" \t", colon + 1);
        const size_t end   = line.find_last_not_of(" \t\r");
        request.headers[name] =
            begin == std::string::npos || end < begin ? std::string() : line.substr(begin, end - begin + 1);
    }
    return true;
}

const char* statusText(int status)
{
    switch (status)
    {
        case 200:
            return "OK";
        case 400:
            return "Bad Request";
        case 403:
            return "Forbidden";
        case 404:
            return "Not Found";
        case 503:
            return "Service Unavailable";
        default:
            return "Error";
    }
}

}  // namespace

std::string HttpRequest::param(const std::string& name, const std::string& fallback) const
{
    const auto it = query.find(name);
    return it == query.end() ? fallback : it->second;
}

HttpServer::HttpServer(uint16_t port, Handler handler)
    : port_(port)
    , handler_(std::move(handler))
{
    thread_ = std::thread([this] { run(); });
}

HttpServer::~HttpServer()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
    }
    wake_.notify_all();
    thread_.join();
}

void HttpServer::run()
{
    int listener = -1;
    while (!stopping_)
    {
        if (listener < 0)
        {
            listener = openListener();
            if (listener < 0)
            {
                sleepFor(REOPEN_INTERVAL);
                continue;
            }
        }

        const int socket = accept(listener, nullptr, nullptr);
        if (socket >= 0)
        {
            serve(socket);
            close(socket);
        }
        else if (wouldBlock() || errno == ECONNABORTED)
        {
            sleepFor(ACCEPT_INTERVAL);
        }
        else
        {
            // 本体のスリープから戻ると、ソケットが使えなくなっていることがある。開き直す
            close(listener);
            listener = -1;
            sleepFor(REOPEN_INTERVAL);
        }
    }
    if (listener >= 0)
        close(listener);
}

int HttpServer::openListener() const
{
    const int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0)
        return -1;

    const int enable = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable));

    sockaddr_in address{};
    address.sin_family      = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port        = htons(port_);
    if (!setNonBlocking(listener) || bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 ||
        listen(listener, 4) != 0)
    {
        brls::Logger::warning("debug: failed to listen on port {}: {}", port_, std::strerror(errno));
        close(listener);
        return -1;
    }
    brls::Logger::info("debug: listening on port {}", port_);
    return listener;
}

void HttpServer::serve(int socket)
{
    std::string header;
    if (!setNonBlocking(socket) || !receiveHeader(socket, header))
        return;

    HttpRequest request;
    HttpResponse response;
    if (parseRequest(header, request))
        response = handler_(request);
    else
        response = {400, "text/plain", "bad request\n"};

    std::ostringstream head;
    head << "HTTP/1.1 " << response.status << ' ' << statusText(response.status) << "\r\n"
         << "Content-Type: " << response.contentType << "; charset=utf-8\r\n"
         << "Content-Length: " << response.body.size() << "\r\n"
         << "Cache-Control: no-store\r\n"
         << "Connection: close\r\n\r\n";
    sendAll(socket, head.str() + response.body);
    shutdown(socket, SHUT_WR);
}

bool HttpServer::receiveHeader(int socket, std::string& header)
{
    const Deadline deadline = std::chrono::steady_clock::now() + RECEIVE_TIMEOUT;
    char buffer[1024];
    while (!expired(deadline) && header.size() < MAX_HEADER_SIZE)
    {
        const ssize_t received = recv(socket, buffer, sizeof(buffer), 0);
        if (received > 0)
        {
            header.append(buffer, static_cast<size_t>(received));
            if (header.find("\r\n\r\n") != std::string::npos)
                return true;
        }
        else if (received < 0 && wouldBlock())
            sleepFor(IO_INTERVAL);
        else
            return false;
    }
    return false;
}

void HttpServer::sendAll(int socket, const std::string& data)
{
    const Deadline deadline = std::chrono::steady_clock::now() + SEND_TIMEOUT;
    size_t sent             = 0;
    while (sent < data.size() && !expired(deadline))
    {
        const ssize_t result = send(socket, data.data() + sent, data.size() - sent, SEND_FLAGS);
        if (result > 0)
            sent += static_cast<size_t>(result);
        else if (result < 0 && wouldBlock())
            sleepFor(IO_INTERVAL);
        else
            return;
    }
}

void HttpServer::sleepFor(std::chrono::milliseconds duration)
{
    std::unique_lock<std::mutex> lock(mutex_);
    wake_.wait_for(lock, duration, [this] { return stopping_.load(); });
}

bool HttpServer::expired(Deadline deadline) const
{
    return stopping_ || std::chrono::steady_clock::now() >= deadline;
}

}  // namespace komono::debug
