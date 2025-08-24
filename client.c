#include <stdio.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <dirent.h>

#define BUFSIZE 4096

void errorprint(char* msg) {
	printf("%s\n", msg);
	exit(-1);
}

int main(int argc, char* argv[]) {
	int sock = 0;
	struct sockaddr_in addr;
	socklen_t addr_size = sizeof(addr);
	
	// 입력 확인
	if (argc != 3) {
		errorprint("Usage : <IP> <port>");
	}
	
	// socket()
	sock = socket(AF_INET, SOCK_STREAM, 0);
	if (sock == -1) {
		printf("socket() error\n");
		exit(-1);
	}
	
	// server_addr 선언
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = PF_INET;
	addr.sin_addr.s_addr = inet_addr(argv[1]);
	addr.sin_port = htons(atoi(argv[2]));
	
	// connect()
	if (connect(sock, (struct sockaddr*) &addr, sizeof(addr)) == -1) {
		errorprint("connect() error\n");
	}
	
	// 변수 선언
	size_t read_byte = 0, total_byte = 0, received_byte = 0, len = 0;
	char buffer[BUFSIZE] = "";
	char cmd[BUFSIZE] = "";
	char* cmd_first = "";
	
	// server와 통신
	while (true) {
		
		// buffer, cmd 초기화
		for (int i = 0; i < BUFSIZE; i ++) {
			buffer[i] = 0;
			cmd[i] = 0;
		}
		
		// command 입력 받기
		printf("Insert Command : ");
		fgets(buffer, sizeof(buffer), stdin);
		
		// server의 strtok()을 위해 command 마지막에 " " 삽입
		buffer[strlen(buffer)-1] = ' ';
		
		// cmd_first에 명령어 종류 저장
		strcpy(cmd, buffer);
		cmd_first = strtok(cmd, " ");
		
		// pwd
		if (strcmp(cmd_first, "pwd") == 0) {
			
			// data 크기 전송
			len = strlen(buffer);
			write(sock, &len, sizeof(len));
			
			// data 전송
			write(sock, buffer, len);
			
			// data 크기 수신
			read(sock, &total_byte, sizeof(total_byte));
			
			// TCP 특유의 파편화 때문에 명령어의 크기만큼 받을 때까지 입력 받기
			received_byte = 0;
			if (received_byte < total_byte) {
				read_byte = read(sock, &buffer[received_byte], total_byte);
				received_byte += read_byte;
			}
			
			printf("[pwd] %s\n", buffer);
		}
		
		// cd
		else if (strcmp(cmd_first, "cd") == 0) {
			
			char* arg = strtok(NULL, " ");
			
			// file path를 입력하지 않았을 경우
			if (arg == NULL) {
				printf("Usage cd <file path>\n");
				continue;
			}
			
			// data 크기 전송
			len = strlen(buffer);
			write(sock, &len, sizeof(len));
			
			// data 전송
			write(sock, buffer, len);
		
			// data 크기 수신
			read(sock, &total_byte, sizeof(total_byte));
			
			// TCP 특유의 파편화 때문에 명령어의 크기만큼 받을 때까지 입력 받기
			received_byte = 0;
			if (received_byte < total_byte) {
				read_byte = read(sock, &buffer[received_byte], total_byte);
				received_byte += read_byte;
			}
			
			printf("[cd] %s\n", buffer);
		}
		
		// ls
		else if (strcmp(cmd_first, "ls") == 0) {
			
			// data 크기 전송
			len = strlen(buffer);
			write(sock, &len, sizeof(len));
			
			// data 전송
			write(sock, buffer, len);
		
			printf("[ls] %s\n", buffer);
			printf("file list\n");
			printf("--------------------------\n");
			// 디렉토리에 존재하는 파일 개수 수신
			int file_num = 0;
			read(sock, &file_num, sizeof(file_num));
			
			// file 목록 출력
			char file_name[256];
			for (int j = 0; j < file_num; j ++) {
				
				// TCP 특유의 파편화 때문에 명령어의 크기만큼 받을 때까지 입력 받기
				received_byte = 0;
				if (received_byte < 256) {
					read_byte = read(sock, &file_name[received_byte], 256);
					received_byte += read_byte;
				}
				printf("[%d] %s\n", j, file_name);
			}
		}
		
		//download
		else if (strcmp(cmd_first, "download") == 0) {
			
			char* arg = strtok(NULL, " ");
			
			// file path를 입력하지 않았을 경우
			if (arg == NULL) {
				printf("Usage download <file path>\n");
				continue;
			}
			
			// data 크기 전송
			len = strlen(buffer);
			write(sock, &len, sizeof(len));
			
			// data 전송
			write(sock, buffer, len);
		
			// file_size 수신
			read(sock, &total_byte, sizeof(total_byte));
			
			// file_size == 0 일 경우 server에 존재하지 않는 파일이라고 판단
			if (total_byte == 0) {
				printf("[download] There is no file name [%s]\n\n", arg);
				continue;
			}
			
			// file data 수신
			received_byte = 0;
			FILE* fp = fopen(arg, "wb");
			while (received_byte < total_byte) {
				size_t buffer_total_size = 0, buffer_receive_byte = 0;
				
				// server가 전송한 buffer의 크기 수신
				read(sock, &buffer_total_size, sizeof(buffer_total_size));
				
				// buffer_total_size만큼 데이터 수신하여 buffer에 저장하기
				while (buffer_receive_byte < buffer_total_size) {
					read_byte = read(sock, &buffer[buffer_receive_byte], buffer_total_size - buffer_receive_byte);
					buffer_receive_byte += read_byte;
				}
				
				// client의 file에 받은 데이터 쓰기
				fwrite(buffer, 1, buffer_total_size, fp);
				received_byte += buffer_total_size;
			}
			
			printf("[download] Success to download file %s\n\n", arg);
			fclose(fp);
		}
		
		// upload
		else if (strcmp(cmd_first, "upload") == 0) {
	
			char* arg = strtok(NULL, " ");
			
			// file path를 입력하지 않았을 경우
			if (arg == NULL) {
				printf("Usage upload <file path>\n");
				continue;
			}
			
			// data 크기 전송
			len = strlen(buffer);
			write(sock, &len, sizeof(len));
			
			// data 전송
			write(sock, buffer, len);
			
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
					
					printf("[upload] file not found\n");
					
					break;
				}
				
				// client가 전송한 이름의 파일을 찾은 경우
				if (strcmp(directory_entry->d_name, arg) == 0) {
					fp = fopen(arg, "rb");
					
					fseek(fp, 0, SEEK_END);
					file_size = ftell(fp);
					fclose(fp);
					
					break;
				}
				
			}
			
			// client가 전송한 이름의 파일이 존재하지 않는 경우 continue
			if (file_size == 0) {
				continue;
			}
			
			// file_size 전송
			write(sock, &file_size, sizeof(file_size));
			
			// file data 전송
			if (file_size != 0) {
				fp = fopen(arg, "rb");
				
				while(feof(fp) == 0) {
					
					read_byte = fread(buffer, 1, BUFSIZE, fp);
					
					// buffer에 저장된 데이터 크기 전송
					write(sock, &read_byte, sizeof(read_byte));
					
					// buffer 전송
					write(sock, buffer, read_byte);
				}
			}
			
			fclose(fp);
			printf("[upload] Success to upload\n\n");
		}
		
		// 잘못된 명령어 입력
		else {
			printf("[error] Wrong command\n\n");
		}
	}
	
	return 0;
}
