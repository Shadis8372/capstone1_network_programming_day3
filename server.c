#include <stdio.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <string.h>
#include <sys/epoll.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdlib.h>
#include <dirent.h>

#define EPOLL_SIZE 10
#define BUFSIZE 4096

void errorprint(char* msg) {
	printf("%s\n", msg);
	exit(-1);
}

int main() {
	int server_sock = 0, client_sock = 0;
	struct sockaddr_in server_addr, client_addr;
	socklen_t server_addr_size = sizeof(server_addr), client_addr_size = sizeof(client_addr);
	
	// socket()
	server_sock = socket(AF_INET, SOCK_STREAM, 0);
	if (server_sock == -1) {
		errorprint("socket() error");
	}
	
	// server_addr 선언
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = PF_INET;
	server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	server_addr.sin_port = 0;
	
	// bind()
	if (bind(server_sock, (struct sockaddr*) &server_addr, sizeof(server_addr)) == -1) {
		errorprint("bind() error");
	}
	
	// 사용중인 IP, 포트 표시
	getsockname(server_sock, (struct sockaddr*) &server_addr, &server_addr_size);
	printf("Usage port : %d\n", ntohs(server_addr.sin_port));
	
	// listen()
	if (listen(server_sock, 10) == -1) {
		errorprint("listen() error");
	}
	
	// 현재 디렉토리 파일 list 출력
	
	
	// epoll setting
	struct epoll_event event;
	struct epoll_event* epoll_events;
	int epoll_count = 0, epfd = 0;
	epfd = epoll_create(EPOLL_SIZE);
	epoll_events = (struct epoll_event*) malloc(sizeof(struct epoll_event) * EPOLL_SIZE);
	
	// server_socket epoll 등록
	event.events = EPOLLIN;
	event.data.fd = server_sock;
	epoll_ctl(epfd, EPOLL_CTL_ADD, server_sock, &event);
	
	
	// 변수 선언
	size_t read_byte = 0, total_byte = 0, received_byte = 0, len = 0;
	char buffer[BUFSIZE] = "";	// read(), write() 등에 사용할 buffer
	char cmd[BUFSIZE] = "";
	
	// client와 통신
	while(true) {
		epoll_count = epoll_wait(epfd, epoll_events, EPOLL_SIZE, -1);
		
		// buffer, cmd 초기화
		for (int i = 0; i < BUFSIZE; i ++) {
			buffer[i] = 0;
			cmd[i] = 0;
		}
		
		if (epoll_count == -1) {
			errorprint("epoll_wait() error");
		}
		
		for (int i = 0; i < epoll_count; i ++) {
			
			// server_socket에 들어온 요청
			if (epoll_events[i].data.fd == server_sock) {
				client_sock = accept(epoll_events[i].data.fd, (struct sockaddr*) &client_addr, &client_addr_size);
				
				event.events = EPOLLIN;
				event.data.fd = client_sock;
				epoll_ctl(epfd, EPOLL_CTL_ADD, client_sock, &event);
				
				printf("[New Connection] fd == %d\n", client_sock);
			}
			
			// client_socket에 들어온 요청
			else {
				printf("[New Request] from %d\n", epoll_events[i].data.fd);
				
				// client로부터 명령어의 크기 받기
				read_byte = read(epoll_events[i].data.fd, &total_byte, sizeof(total_byte));
				
				// read -> write
				
				// client_socket close
				if (read_byte == 0) {
					epoll_ctl(epfd, EPOLL_CTL_DEL, epoll_events[i].data.fd, NULL);
					close(epoll_events[i].data.fd);
					printf("[Close] fd == %d\n", client_sock);
					continue;
				}
				
				// TCP 특유의 파편화 때문에 명령어의 크기만큼 받을 때까지 입력 받기
				received_byte = 0;
				if (received_byte < total_byte) {
					read_byte = read(epoll_events[i].data.fd, &buffer[received_byte], total_byte);
					received_byte += read_byte;
				}
				
				// cmd에 명령어 종류(pwd, ls, cd 등) 저장
				strcpy(cmd, strtok(buffer, " "));
				
				// pwd
				if (strcmp(cmd, "pwd") == 0) {
					
					// buffer에 현재 directory address 저장
					getcwd(buffer, BUFSIZE);
					
					// data 크기 전달
					len = strlen(buffer) + 1;
					write(epoll_events[i].data.fd, &len, sizeof(len));
					
					// data 전달
					write(epoll_events[i].data.fd, buffer, len);
					
					printf("[pwd] %s\n\n", buffer);
					printf("[pwd] Success\n\n");
				}
				
				// cd
				else if (strcmp(cmd, "cd") == 0) {
					char* directory_addr = strtok(NULL, " ");
					
					// cd 수행
					chdir(directory_addr);
					
					// buffer에 현재 directory address 저장
					getcwd(buffer, BUFSIZE);
					
					// data 크기 전달
					len = strlen(buffer) + 1;
					write(epoll_events[i].data.fd, &len, sizeof(len));
					
					// data 전달
					write(epoll_events[i].data.fd, buffer, len);
					
					printf("[cd] %s\n\n", buffer);
					printf("[cd] Success\n\n");
				}
				
				// ls
				else if (strcmp(cmd, "ls") == 0) {
					
					// directory path 저장
					char* arg = strtok(NULL, " ");
					
					// client가 directory path를 입력하지 않았을 경우
					if (arg == NULL) {
						arg = "./";
					}
					
					DIR* dir_addr = opendir(arg);
					printf("[ls] ls %s\n", arg);
					printf("file list\n");
					printf("--------------------------\n");
					
					struct dirent* directory_entry;
					int dir_num = 0;
					
					// 파일 개수 구하기
					while (true) {
						directory_entry = readdir(dir_addr);
						
						if (directory_entry == NULL) {
							break;
						}
						
						dir_num ++;
					}
					
					// 파일 개수 전송
					write(epoll_events[i].data.fd, &dir_num, sizeof(dir_num));
					
					// 파일 목록 전송
					closedir(dir_addr);
					dir_addr = opendir(arg);
					
					for (int j = 0; j < dir_num; j ++) {
						directory_entry = readdir(dir_addr);
						write(epoll_events[i].data.fd, directory_entry->d_name, 256);
						printf("[%d] %s\n", j, directory_entry->d_name);
					}
					printf("[ls] Success\n\n");
				}
				
				//download
				else if (strcmp(cmd, "download") == 0) {
					
					// file path 저장
					char* arg = strtok(NULL, " ");
				
					// 현재 디렉토리 open
					DIR* dir_addr = opendir("./");
					
					// 현재 디렉토리에서 client가 전송한 file 찾기
					struct dirent* directory_entry;
					size_t file_size = 0;
					FILE* fp;
					while(true) {
						directory_entry = readdir(dir_addr);
						
						//  client가 전송한 이름의 파일이 존재하지 않는 경우 file_size = 0
						if (directory_entry == NULL) {
							file_size = 0;
							
							printf("[download] file not found\n");
							
							break;
						}
						
						// client가 전송한 이름의 파일을 찾은 경우
						if (strcmp(directory_entry->d_name, arg) == 0) {
							fp = fopen(arg, "rb");
							
							fseek(fp, 0, SEEK_END);
							file_size = ftell(fp);
							fclose(fp);
							
							printf("[download] file found\n");
							
							break;
						}
						
					}
					
					// file_size 전송
					write(epoll_events[i].data.fd, &file_size, sizeof(file_size));
					
					// client가 전송한 이름의 파일이 존재하지 않는 경우 continue
					if (file_size == 0) {
						continue;
					}
					// file data 전송
					if (file_size != 0) {
						fp = fopen(arg, "rb");
						
						while(feof(fp) == 0) {
							
							read_byte = fread(buffer, 1, BUFSIZE, fp);
							
							// buffer에 저장된 데이터 크기 전송
							write(epoll_events[i].data.fd, &read_byte, sizeof(read_byte));
							
							// buffer 전송
							write(epoll_events[i].data.fd, buffer, read_byte);
						}
					}
					
					fclose(fp);
					printf("[download] Success\n\n");
				}
				
				// upload
				else if (strcmp(cmd, "upload") == 0) {
					
					// file name 저장
					char* arg = strtok(NULL, " ");
					
					// file_size 수신
					read(epoll_events[i].data.fd, &total_byte, sizeof(total_byte));
					
					// file data 수신
					received_byte = 0;
					FILE* fp = fopen(arg, "wb");
					while (received_byte < total_byte) {
						size_t buffer_total_size = 0, buffer_receive_byte = 0;
						
						// server가 전송한 buffer의 크기 수신
						read(epoll_events[i].data.fd, &buffer_total_size, sizeof(buffer_total_size));
						
						// buffer_total_size만큼 데이터 수신하여 buffer에 저장하기
						while (buffer_receive_byte < buffer_total_size) {
							read_byte = read(epoll_events[i].data.fd, &buffer[buffer_receive_byte], buffer_total_size - buffer_receive_byte);
							buffer_receive_byte += read_byte;
						}
						
						// client의 file에 받은 데이터 쓰기
						fwrite(buffer, 1, buffer_total_size, fp);
						received_byte += buffer_total_size;
					}
					
					printf("[upload] Success to upload file %s\n\n", arg);
					fclose(fp);
				}
			}
		}
	}
	
	return 0;
}
