#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>
#include <cstdio>
#include <cstring>

constexpr int kPort = 8080;

int main() {
    // 1. socket：申请一个 TCP 端点（IPv4 + 流式套接字）
    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) { perror("socket"); return 1; }

    // 允许重启服务器时立即复用 8080 端口，避免被 TIME_WAIT 状态卡住
    int opt = 1;
    setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 2. bind：绑定 0.0.0.0:8080（0.0.0.0 表示监听本机所有网卡）
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(kPort);  // 端口号转网络字节序（大端）
    if (bind(listenfd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind"); return 1;
    }

    // 3. listen：开始监听，backlog 是半连接+全连接队列的长度上限
    if (listen(listenfd, 5) < 0) { perror("listen"); return 1; }
    std::cout << "listening on 0.0.0.0:" << kPort << " ..." << std::endl;

    // 4. accept 循环：第 1 天先串行处理，一次只服务一个连接
    while (true) {
        sockaddr_in client{};
        socklen_t len = sizeof(client);
        int connfd = accept(listenfd, (sockaddr*)&client, &len);
        if (connfd < 0) { perror("accept"); continue; }

        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client.sin_addr, ip, sizeof(ip));
        std::cout << "\n=== new connection from " << ip << ":"
                  << ntohs(client.sin_port) << " ===" << std::endl;

        // 5. recv：读一次请求并原样打印（第 2 天会拿这段文本做解析）
        char buf[4096];
        ssize_t n = recv(connfd, buf, sizeof(buf) - 1, 0);
        if (n > 0) {
            buf[n] = '\0';
            std::cout << "----- raw request (" << n << " bytes) -----\n"
                      << buf
                      << "\n----- end of request -----" << std::endl;
        } else if (n == 0) {
            std::cout << "peer closed connection" << std::endl;
        } else {
            perror("recv");
        }

        // 6. 返回 "OK"：HTTP 换行必须是 \r\n，Content-Length 必须准确
        const char body[] = "OK";
        char resp[256];
        int m = snprintf(resp, sizeof(resp),
                         "HTTP/1.1 200 OK\r\n"
                         "Content-Type: text/plain\r\n"
                         "Content-Length: %zu\r\n"
                         "Connection: close\r\n"
                         "\r\n"
                         "%s",
                         strlen(body), body);
        send(connfd, resp, m, 0);  // 第 1 天先忽略短写，后面非阻塞 IO 再处理

        close(connfd);  // 一请求一关闭，keep-alive 留到第 5 天
    }

    close(listenfd);
    return 0;
}