FROM gcc:13 AS builder

WORKDIR /app

# Download single-header dependencies
RUN curl -sSL https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h -o httplib.h && \
    curl -sSL https://github.com/nlohmann/json/releases/latest/download/json.hpp -o json.hpp

COPY Message.h Node.h Node.cpp server.cpp ./

RUN g++ -std=c++17 -O2 -pthread -static-libstdc++ -static-libgcc server.cpp Node.cpp -o node_service

# Slim runtime image
FROM debian:bookworm-slim
WORKDIR /app
COPY --from=builder /app/node_service /app/node_service

ENTRYPOINT ["/app/node_service"]