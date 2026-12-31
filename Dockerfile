FROM gcc:14 AS builder
WORKDIR /src
COPY main.cpp httplib.h ./
RUN g++ -O2 -std=c++17 main.cpp -pthread -o webserver

FROM debian:trixie-slim
WORKDIR /app
COPY --from=builder /src/webserver ./webserver
COPY ["actual website files", "./actual website files"]
EXPOSE 8080
CMD ["./webserver"]
