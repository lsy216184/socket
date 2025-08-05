# 컴파일러 설정
CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2

# Boost 라이브러리 링크
LIBS = -lboost_system -pthread

# 디렉토리
CLIENT_DIR = client
SERVER_DIR = server
BIN_DIR = bin

# 파일들
CLIENT_SRCS = $(CLIENT_DIR)/main.cpp $(CLIENT_DIR)/tcp/tcp_client.cpp $(CLIENT_DIR)/observer/connect_observer.cpp  
SERVER_SRCS = $(SERVER_DIR)/main.cpp $(SERVER_DIR)/tcp/tcp_server.cpp

CLIENT_BIN = $(BIN_DIR)/client
SERVER_BIN = $(BIN_DIR)/server

# 기본 빌드 대상
all: $(CLIENT_BIN) $(SERVER_BIN)

# 클라이언트 빌드
$(CLIENT_BIN): $(CLIENT_SRCS)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

# 서버 빌드
$(SERVER_BIN): $(SERVER_SRCS)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

# 실행 명령
server: $(SERVER_BIN)
	./$(SERVER_BIN)

client: $(CLIENT_BIN)
	./$(CLIENT_BIN)

# 정리
clean:
	rm -rf $(BIN_DIR)
