# Lab3 - 쓰레드, 소켓 및 GUI 프로그래밍

## 1. 프로젝트 개요

리눅스 환경에서 쓰레드, 소켓 및 GUI 프로그래밍의
기본 개념을 학습하고 이를 활용한 응용 프로그램을 구현한 프로젝트이다.

POSIX 쓰레드, 동기화 기법, TCP 소켓 통신,
HTTP 웹서버 및 GTK 기반 GUI 프로그램으로 구성하였다.

## 2. 개발 환경

| 구분 | 내용 |
|---|---|
| 운영체제 | Ubuntu 24.04 LTS |
| 개발 언어 | C, HTML |
| 컴파일러 | GCC |
| 빌드 도구 | Make |
| 디버깅 도구 | GDB |
| 쓰레드 | POSIX pthread |
| 동기화 | Mutex, Semaphore, Condition Variable |
| 네트워크 | TCP Socket |
| GUI | GTK 3 |
| 버전 관리 | Git, GitHub |

## 3. 실습 구성

| 실습 | 디렉터리 | 주요 기능 |
|---|---|---|
| 5.2 | 01_thread_basic | 쓰레드 생성, 실행, 종료 및 반환값 처리 |
| 5.3 | 02_bounded_buffer | 다중 생산자·소비자 제한 버퍼 |
| 5.4 | 03_thread_sync | 부모·자식 쓰레드 교대 출력 |
| 5.5 | 04_socket_basic | TCP 서버 및 클라이언트 통신 |
| 5.6 | 05_multi_client_chat | 다중 클라이언트 채팅 |
| 5.7 | 06_http_server | HTTP GET, POST 및 CGI 실행 |
| 5.8 | 07_gui_basic | GTK 위젯 및 이벤트 처리 |
| 5.9 | 08_text_editor | 파일 열기, 편집 및 저장 |
| 5.10 | 09_gui_messenger | GUI 채팅방 및 파일 전송 |

## 4. 개발 환경 설치

```bash
sudo apt update
sudo apt install -y build-essential gcc make git gdb \
pkg-config libgtk-3-dev curl netcat-openbsd
```

## 5. 실습별 컴파일 및 실행 방법

### 5.2 쓰레드 기본 실습

```bash
cd 01_thread_basic
gcc -Wall -Wextra -pthread thread_basic.c -o thread_basic
./thread_basic
```

- 작업 쓰레드 3개 생성
- 쓰레드별 작업 수행 및 결과 반환
- pthread_join을 이용한 종료 동기화

### 5.3 생산자·소비자 제한 버퍼

```bash
cd 02_bounded_buffer
gcc -Wall -Wextra -pthread bounded_buffer.c -o bounded_buffer
./bounded_buffer
```

- 생산자 및 소비자 쓰레드 각각 2개
- 크기 5의 원형 제한 버퍼
- Mutex 및 Semaphore 기반 동기화
- 생산·소비 데이터 검증

### 5.4 부모·자식 쓰레드 교대 출력

```bash
cd 03_thread_sync
gcc -Wall -Wextra -pthread thread_sync.c -o thread_sync
./thread_sync
```

- 이진 플래그를 이용한 실행 순서 제어
- Mutex 및 Condition Variable 적용
- 1초 간격 메시지 교대 출력

### 5.5 TCP 소켓 기본 실습

```bash
cd 04_socket_basic
gcc -Wall -Wextra server.c -o server
gcc -Wall -Wextra client.c -o client
```

서버 터미널:

```bash
./server
```

클라이언트 터미널:

```bash
./client
```

- TCP 기반 양방향 메시지 송수신
- 서버 주소: 127.0.0.1:8080

### 5.6 다중 클라이언트 채팅

```bash
cd 05_multi_client_chat
gcc -Wall -Wextra -pthread chat_server.c -o chat_server
gcc -Wall -Wextra chat_client.c -o chat_client
```

서버 실행:

```bash
./chat_server
```

각각의 터미널에서 클라이언트 실행:

```bash
./chat_client User1
./chat_client User2
./chat_client User3
```

- 멀티쓰레드 기반 다중 클라이언트 처리
- 사용자 이름 등록 및 중복 제한
- 브로드캐스트 메시지 전달
- 서버 주소: 127.0.0.1:9000

### 5.7 HTTP 웹서버

```bash
cd 06_http_server
make
./http_server
```

웹브라우저 접속 주소:

http://127.0.0.1:8081/

- HTTP GET 및 POST 요청 처리
- 정적 HTML 페이지 제공
- CGI 프로그램 실행 및 동적 응답 생성
- HTTP 상태 코드 및 오류 처리

### 5.8 GTK GUI 기본 실습

```bash
cd 07_gui_basic
gcc -Wall -Wextra gui_basic.c -o gui_basic \
$(pkg-config --cflags --libs gtk+-3.0)
./gui_basic
```

- GTK 기본 위젯 구성
- 사용자 입력 처리
- 시그널 및 콜백 함수 활용
- GUI 이벤트 처리

### 5.9 GTK 파일 편집기

```bash
cd 08_text_editor
gcc -Wall -Wextra text_editor.c -o text_editor \
$(pkg-config --cflags --libs gtk+-3.0)
./text_editor
```

- 새 문서 생성
- 기존 파일 열기
- 텍스트 편집 및 저장
- 다른 이름으로 저장
- 복사, 잘라내기 및 붙여넣기
- 글자 수 및 줄 수 표시
- 미저장 변경 사항 확인

### 5.10 GUI 메신저 및 파일 전송

```bash
cd 09_gui_messenger
make
```

서버 터미널:

```bash
./messenger_server
```

사용자별 터미널:

```bash
./messenger_client User1 Lab3
./messenger_client User2 Lab3
./messenger_client User3 Room2
```

- GTK 기반 GUI 메신저
- 사용자 이름 등록
- 다중 사용자 및 채팅방 구성
- 채팅방별 독립적인 메시지 전달
- TCP 기반 바이너리 파일 전송
- 수신 파일 자동 저장
- 네트워크 수신 쓰레드와 GUI 처리 분리
- 서버 주소: 127.0.0.1:9100

## 6. 실습 검증 항목

| 구분 | 검증 내용 |
|---|---|
| 쓰레드 | 생성, 종료 및 반환값 확인 |
| 제한 버퍼 | 생산·소비 데이터 개수 및 총합 비교 |
| 동기화 | 실행 순서 및 교대 출력 확인 |
| 소켓 | 서버·클라이언트 메시지 송수신 |
| 다중 채팅 | 다중 사용자 연결 및 메시지 전달 |
| HTTP | GET, POST, CGI 및 상태 코드 확인 |
| GUI | 사용자 입력 및 이벤트 처리 |
| 파일 편집기 | 파일 생성, 편집 및 저장 내용 비교 |
| GUI 메신저 | 채팅방 분리 및 파일 무결성 확인 |

## 7. 실습 요약

쓰레드, 동기화, 소켓 통신, 프로세스 제어,
파일 입출력 및 GUI 프로그래밍을 개별적으로 구현하고,
이를 GUI 메신저 프로그램으로 통합하였다.

본 프로젝트는 리눅스 시스템 프로그래밍 학습을 목적으로
구성한 교육용 프로그램이다.

## 8. 참고 자료

- Linux Manual Pages: https://man7.org/linux/man-pages/
- GTK 3 Documentation: https://docs.gtk.org/gtk3/
- MDN HTTP Documentation: https://developer.mozilla.org/ko/docs/Web/HTTP
- CGI Specification: https://www.rfc-editor.org/rfc/rfc3875
